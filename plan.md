# VexEngine - Frostbite-Inspired Architecture

## Vision
Build a lean, performance-focused engine using Frostbite's core principles:
- **Simple, focused systems** - Each file does one thing well
- **Data-oriented where it matters** - Transforms, rendering, particles
- **Pragmatic architecture** - Keep OOP for game logic, UI, tools
- **Profile-driven optimization** - Measure first, optimize only bottlenecks

## Current State

### What We Have
- Basic Vulkan renderer with swap chain
- Simple transform system
- GameObject architecture (transitioning to ECS)
- Frame-based rendering loop

### Immediate Problems (Fix First)
1. **vkDeviceWaitIdle() in render loop** - Killing performance
2. **Creating GameObjects every frame** - Massive allocations
3. **No frame limiting** - Running uncapped
4. **No profiling** - Flying blind

## Architecture Principles (Frostbite-Style)

### Use DOD Only Where It Matters

**DOD Systems (Performance Critical):**
- Transforms - Updating thousands per frame
- Particles - Simple objects, many instances
- Rendering - Batching, instancing, culling
- Animation - Bone matrix calculations

**OOP Systems (Keep Simple):**
- Game logic - AI, quests, gameplay
- UI - Event-driven, complex hierarchies
- Tools - Developer productivity first
- Asset loading - I/O bound, not CPU bound

### The 80/20 Rule
- 80% of code stays OOP (readable, maintainable)
- 20% uses DOD (the hot paths)
- That 20% gives 80% of performance gains

## Implementation Phases

### Phase 0: Fix Critical Issues (1 week)
**Must fix before anything else:**
1. Remove vkDeviceWaitIdle() from render loop
2. Stop creating GameObjects every frame
3. Add frame rate limiting (60/144 FPS)
4. Add FPS counter and basic profiling

### Phase 1: Core Systems (2-3 weeks)
**Transform System (DOD)**
```cpp
struct TransformSystem {
    // SoA layout for cache efficiency
    float* positionsX, *positionsY, *positionsZ;
    float* rotationsX, *rotationsY, *rotationsZ;
    float* scales;
    uint32_t count;
    
    void UpdateBatch();  // SIMD operations
};
```

**Camera System**
- View/projection matrices
- Frustum culling data
- Simple FPS/orbit controllers

### Phase 2: Rendering Pipeline (2-3 weeks)
**Batch Renderer**
- Instance data buffers
- Material sorting
- Draw call batching
- GPU-driven rendering

**Resource Management**
- Mesh pools
- Texture atlas
- Shader cache

### Phase 3: Particle System (1-2 weeks)
**Pure DOD from start**
```cpp
struct ParticleSystem {
    // Separate arrays for SIMD
    float* posX, *posY, *posZ;
    float* velX, *velY, *velZ;
    float* life;
    uint32_t count;
    
    void Update(float dt);  // Process 4 at a time
    void Render();          // Instanced drawing
};
```

### Phase 4: Simple Job System (2 weeks)
**Basic parallelism**
- Thread pool
- Work queue
- Parallel-for loops
- No complex dependencies

### Phase 5: Memory Management (1 week)
- Frame allocator (temp data)
- Pool allocators (fixed size)
- Ring buffer (GPU uploads)

## File Organization (Frostbite-Style)

### Keep Files Small and Focused
```
src/
├── core/
│   ├── engine.hpp/cpp          # Main engine loop
│   ├── frame_context.hpp       # Per-frame data
│   └── time.hpp/cpp           # Delta time, FPS
├── world/
│   ├── transform_system.hpp/cpp # DOD transforms
│   ├── entity_manager.hpp/cpp   # ECS entities
│   └── component_pool.hpp       # Component storage
├── rendering/
│   ├── batch_renderer.hpp/cpp   # Draw call batching
│   ├── mesh_pool.hpp/cpp        # Mesh instances
│   └── gpu_resources.hpp/cpp    # Buffer management
├── systems/
│   ├── particle_system.hpp/cpp  # DOD particles
│   ├── camera_system.hpp/cpp    # Camera controls
│   └── input_system.hpp/cpp     # Input handling
└── game/                        # Game-specific (OOP)
    ├── player.hpp/cpp
    ├── enemy.hpp/cpp
    └── game_logic.hpp/cpp
```

### One System Per File
- Transform system handles ALL transforms
- Renderer handles ALL drawing
- Particle system handles ALL particles
- No mixing responsibilities

## Performance Targets

### Minimum Goals
- 60 FPS with 10,000 cubes
- <1000 draw calls per frame
- <16ms frame time
- <100MB memory usage

### Stretch Goals
- 144 FPS with 10,000 objects
- GPU-driven rendering
- <500 draw calls
- Multi-threaded update

## Tools & Profiling

### Essential Tools
- **Tracy** - Frame profiling
- **RenderDoc** - GPU debugging  
- **FPS counter** - Basic metric
- **Memory tracker** - Allocation counting

### What to Measure
- Frame time breakdown
- Draw call count
- Memory allocations per frame
- Cache miss rate (if CPU bound)

## Key Takeaways

### Frostbite's Success Formula
1. **Profile everything** - No guessing
2. **Simple files** - One purpose each
3. **DOD for hot paths** - Transforms, particles, rendering
4. **OOP for game logic** - Readable, debuggable
5. **Incremental changes** - Never big rewrites

### Remember
- **Don't optimize what isn't slow**
- **Keep code simple and focused**
- **Measure before and after**
- **Ship games, not tech demos**