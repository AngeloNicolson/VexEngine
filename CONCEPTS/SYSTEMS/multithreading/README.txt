Multithreading in Game Engines

OVERVIEW
Modern game engines must utilize multiple CPU cores effectively to achieve high performance. This involves careful design of thread-safe systems, data structures, and communication patterns while avoiding common concurrency pitfalls.

THREADING MODELS

Fork-Join Model:
- Main thread spawns worker threads for parallel tasks
- Workers complete tasks and synchronize back to main thread
- Simple but can cause thread starvation

Producer-Consumer Model:
- One thread produces work, others consume it
- Good for streaming systems and background processing
- Requires careful queue management

Actor Model:
- Each system/component runs in its own thread
- Communication via message passing
- Reduces shared state but increases complexity

Fiber Model:
- Cooperative multitasking within threads
- Low switching overhead
- Complex debugging but very efficient

GAME ENGINE THREADING PATTERNS

Main Thread Responsibilities:
- Game logic and scripting
- Input processing  
- AI decision making
- Frame orchestration

Render Thread:
- Command buffer generation
- GPU resource management
- Graphics API calls
- Often runs one frame behind main thread

Worker Thread Pool:
- Physics simulation
- Audio processing
- Asset streaming
- Background computations

I/O Thread:
- File system operations
- Network communication
- Asset decompression
- Database queries

THREAD-SAFE DATA STRUCTURES

Lock-Free Queue (Single Producer, Single Consumer):
template<typename T>
class SPSCQueue {
private:
  std::atomic<size_t> head{0};
  std::atomic<size_t> tail{0};
  T* buffer;
  size_t capacity;

public:
  bool enqueue(const T& item) {
    size_t currentTail = tail.load(std::memory_order_relaxed);
    size_t nextTail = (currentTail + 1) % capacity;
    
    if(nextTail == head.load(std::memory_order_acquire)) {
      return false; // Queue full
    }
    
    buffer[currentTail] = item;
    tail.store(nextTail, std::memory_order_release);
    return true;
  }
  
  bool dequeue(T& item) {
    size_t currentHead = head.load(std::memory_order_relaxed);
    
    if(currentHead == tail.load(std::memory_order_acquire)) {
      return false; // Queue empty
    }
    
    item = buffer[currentHead];
    head.store((currentHead + 1) % capacity, std::memory_order_release);
    return true;
  }
};

Thread-Safe Object Pool:
template<typename T>
class ThreadSafePool {
private:
  std::stack<std::unique_ptr<T>> pool;
  std::mutex poolMutex;

public:
  std::unique_ptr<T> acquire() {
    std::lock_guard<std::mutex> lock(poolMutex);
    if(pool.empty()) {
      return std::make_unique<T>();
    }
    
    auto item = std::move(pool.top());
    pool.pop();
    return item;
  }
  
  void release(std::unique_ptr<T> item) {
    std::lock_guard<std::mutex> lock(poolMutex);
    pool.push(std::move(item));
  }
};

SYNCHRONIZATION PRIMITIVES

Atomic Operations:
// Lock-free reference counting
class RefCounted {
  std::atomic<int> refCount{1};
  
public:
  void addRef() {
    refCount.fetch_add(1, std::memory_order_relaxed);
  }
  
  void release() {
    if(refCount.fetch_sub(1, std::memory_order_acq_rel) == 1) {
      delete this;
    }
  }
};

Memory Barriers:
// Ensure ordering of memory operations
std::atomic_thread_fence(std::memory_order_acquire);  // Read barrier
std::atomic_thread_fence(std::memory_order_release);  // Write barrier
std::atomic_thread_fence(std::memory_order_seq_cst);  // Full barrier

Read-Write Locks:
// Multiple readers, single writer
std::shared_mutex resourceMutex;

void readResource() {
  std::shared_lock<std::shared_mutex> lock(resourceMutex);
  // Multiple threads can read simultaneously
}

void writeResource() {
  std::unique_lock<std::shared_mutex> lock(resourceMutex);
  // Only one thread can write
}

CACHE COHERENCY ISSUES

False Sharing:
// Problem: Adjacent data modified by different threads
struct BadLayout {
  alignas(64) int threadOneCounter;  // Cache line 1
  alignas(64) int threadTwoCounter;  // Cache line 2  
};

// Solution: Pad to separate cache lines
struct GoodLayout {
  alignas(64) int threadOneCounter;
  char padding[64 - sizeof(int)];
  int threadTwoCounter;
};

Cache Line Ping-Ponging:
- Occurs when threads alternate access to shared data
- Solution: Minimize shared mutable state
- Use thread-local storage where possible

MEMORY ORDERING

Relaxed Ordering:
// No synchronization or ordering constraints
counter.fetch_add(1, std::memory_order_relaxed);

Acquire-Release Ordering:
// Synchronizes access to other memory locations
flag.store(true, std::memory_order_release);  // Writer
while(!flag.load(std::memory_order_acquire)); // Reader

Sequential Consistency:
// Strongest ordering, easiest to reason about
// But potentially slower performance
flag.store(true, std::memory_order_seq_cst);

COMMON PATTERNS

Double-Checked Locking:
class Singleton {
private:
  static std::atomic<Singleton*> instance;
  static std::mutex creationMutex;
  
public:
  static Singleton* getInstance() {
    Singleton* tmp = instance.load(std::memory_order_acquire);
    if(tmp == nullptr) {
      std::lock_guard<std::mutex> lock(creationMutex);
      tmp = instance.load(std::memory_order_relaxed);
      if(tmp == nullptr) {
        tmp = new Singleton();
        instance.store(tmp, std::memory_order_release);
      }
    }
    return tmp;
  }
};

RAII Lock Management:
class ScopedLock {
  std::mutex& mtx;
public:
  ScopedLock(std::mutex& m) : mtx(m) { mtx.lock(); }
  ~ScopedLock() { mtx.unlock(); }
};

Thread-Local Storage:
thread_local MemoryAllocator threadAllocator;

void someFunction() {
  // Each thread has its own allocator instance
  void* memory = threadAllocator.allocate(1024);
}

PERFORMANCE CONSIDERATIONS

Lock Contention:
- Use fine-grained locking instead of coarse locks
- Consider lock-free data structures
- Profile lock wait times regularly

Thread Affinity:
- Pin threads to specific CPU cores
- Avoid thread migration costs
- Consider NUMA topology

Work Distribution:
- Balance work across available cores
- Avoid thread starvation
- Use work-stealing queues

DEBUGGING MULTITHREADED CODE

Common Issues:
- Race conditions: Non-deterministic behavior
- Deadlocks: Threads waiting for each other
- Livelocks: Threads continuously change state
- Priority inversion: Low priority work blocks high priority

Debugging Tools:
- Thread Sanitizer (TSan) for race detection
- Helgrind for race and deadlock detection
- Intel Inspector for threading analysis
- Custom logging with thread IDs and timestamps

INTEGRATION WITH ECS

Component Access:
// Read-only systems can run in parallel
class RenderSystem {
  void update(ComponentManager& components) {
    // Only reads Transform and Mesh components
    // Safe to run parallel with other read-only systems
  }
};

// Write systems need synchronization
class MovementSystem {
  void update(ComponentManager& components) {
    // Modifies Transform components
    // Cannot run parallel with other systems accessing Transform
  }
};

System Scheduling:
// Dependency graph determines execution order
SystemScheduler scheduler;
scheduler.addSystem<InputSystem>();
scheduler.addSystem<MovementSystem>({InputSystem});
scheduler.addSystem<RenderSystem>({MovementSystem});

Archetype Threading:
// Different archetypes can be processed in parallel
parallel_for(archetypes, [](Archetype& arch) {
  if(arch.matches<Transform, Velocity>()) {
    updateMovement(arch);
  }
});

BEST PRACTICES

Design Principles:
- Minimize shared mutable state
- Prefer immutable data structures
- Use message passing over shared memory
- Design for lock-free operation when possible

Performance Rules:
- Measure before optimizing
- Profile on target hardware
- Consider cache effects in design
- Avoid premature optimization

Safety Guidelines:
- Use RAII for resource management
- Prefer standard library primitives
- Document threading assumptions
- Test thoroughly on multicore systems