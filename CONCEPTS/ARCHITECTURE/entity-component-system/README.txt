Entity Component System (ECS)

OVERVIEW
Entity Component System is an architectural pattern used in game engines to compose game objects from reusable components rather than using inheritance hierarchies. This approach enables better data locality, performance, and flexibility.

CORE CONCEPTS

Entity
- Simple ID (usually just an integer)
- No data or behavior itself
- Acts as a key to link components together

Component  
- Pure data containers (no behavior)
- Stored in contiguous arrays for cache efficiency
- Examples: Transform, Mesh, Physics, Health

System
- Contains all the logic/behavior
- Operates on entities that have specific component combinations
- Processes components in bulk for better performance

DATA-ORIENTED BENEFITS

Structure of Arrays (SoA) vs Array of Structures (AoS)
Traditional OOP (AoS):
  GameObject[1000] = {position, velocity, health, mesh, ...}
  
ECS (SoA):  
  Positions[1000] = {x,y,z, x,y,z, ...}
  Velocities[1000] = {x,y,z, x,y,z, ...}
  Health[1000] = {100, 75, 50, ...}

Cache Efficiency:
- Systems only load components they need
- Linear memory access patterns
- Better CPU cache utilization
- SIMD vectorization opportunities

FROSTBITE ENGINE APPROACH
Frostbite uses "EntityManager" with:
- Component pools allocated in blocks
- Bitsets for fast component queries
- Systems iterate over component arrays directly
- Hot/cold data separation for memory efficiency

HALO ENGINE APPROACH  
Bungie's approach combines:
- Traditional objects for complex game logic
- ECS for performance-critical systems (rendering, physics)
- Hybrid approach: "Use the right tool for the right job"

IMPLEMENTATION STRATEGIES

Archetype-based ECS:
- Groups entities by component signature
- All entities with same components stored together
- Fast iteration, slower entity creation/deletion

Sparse Set ECS:
- Components stored in separate sparse sets
- Faster entity creation/deletion
- Slightly slower iteration

PERFORMANCE CHARACTERISTICS

Good for:
- Large numbers of similar entities (1000+ objects)
- Systems that process many entities per frame
- Performance-critical loops (rendering, physics)
- SIMD-friendly operations

Not ideal for:
- Complex, unique game objects with lots of state
- Systems with many conditional branches
- Objects that rarely change or are processed infrequently

COMMON PATTERNS

Query Systems:
  for entity in query(Transform, Velocity):
    transform = get_component(entity, Transform)
    velocity = get_component(entity, Velocity)
    transform.position += velocity * deltaTime

Event Systems:
- Decouple systems using message passing
- Events can trigger component additions/removals
- Helps maintain system independence

Component Dependencies:
- Some components require others (Mesh needs Transform)
- Handle through validation or automatic addition
- Document component relationships clearly

GOTCHAS AND PITFALLS

Memory Fragmentation:
- Component arrays can become fragmented over time
- Regular defragmentation may be needed
- Pool allocators help reduce fragmentation

System Dependencies:
- Order of system execution matters
- Physics before rendering, input before movement
- Dependency graphs help manage execution order

Debugging Complexity:
- Harder to debug than traditional OOP
- Component relationships not always obvious
- Good tooling and visualization essential