# Kondor Engine - Transform System Design Document

## Overview

This document describes the Data-Oriented Design (DOD) approach for the transform system,
inspired by Frostbite's "Culling the Battlefield" architecture.

## Goals

1. **Cache-friendly** - Process thousands of transforms efficiently
2. **SIMD-optimized** - Batch matrix computations with SSE/AVX
3. **Hierarchy support** - Parent-child relationships for mechs, weapons, etc.
4. **GPU-ready** - Efficient upload of world matrices to shaders

---

## Data Layout

### Structure of Arrays (SoA) Transform Storage

```
┌─────────────────────────────────────────────────────────────────────┐
│                     TransformSystem                                  │
├─────────────────────────────────────────────────────────────────────┤
│  positions[]     │ x0,x1,x2,x3... │ y0,y1,y2,y3... │ z0,z1,z2,z3...│
│  rotations[]     │ qx,qy,qz,qw per entity (quaternions)             │
│  scales[]        │ sx,sy,sz per entity (uniform or vec3)            │
│  worldMatrices[] │ mat4 per entity (computed output)                │
│  parentIndices[] │ int32 per entity (-1 = no parent)                │
│  dirtyFlags[]    │ uint8 per entity (needs recompute?)              │
└─────────────────────────────────────────────────────────────────────┘
```

### Why SoA for Transforms?

| Operation | Data Accessed | SoA Benefit |
|-----------|---------------|-------------|
| Frustum culling | positions only | Load only positions, skip rot/scale |
| Physics integration | positions, velocities | Tight loops, no cache pollution |
| Render prep | worldMatrices only | Sequential read for GPU upload |
| Hierarchy update | parentIndices, dirtyFlags | Batch propagation |

---

## Core Data Structures

### TransformData (per-entity, 64 bytes aligned)

```cpp
// Local transform (relative to parent or world if no parent)
struct alignas(16) LocalTransform {
    glm::vec3 position;     // 12 bytes
    float _pad0;            // 4 bytes (align quaternion)
    glm::quat rotation;     // 16 bytes
    glm::vec3 scale;        // 12 bytes
    float _pad1;            // 4 bytes
};  // Total: 48 bytes

// Computed world-space data
struct alignas(64) WorldTransform {
    glm::mat4 matrix;       // 64 bytes - ready for GPU
};
```

### TransformSystem (manages all transforms)

```cpp
// Type aliases for clarity
using TransformID = uint32_t;
using MeshID = uint32_t;
using CellID = uint32_t;

constexpr TransformID INVALID_TRANSFORM = UINT32_MAX;
constexpr MeshID INVALID_MESH = UINT32_MAX;

class TransformSystem {
public:
    // === HOT DATA (accessed every frame for rendering) ===
    std::vector<glm::mat4> worldMatrices;      // Output for GPU

    // === WARM DATA (read frequently, write occasionally) ===
    std::vector<glm::vec3> positions;          // Local position
    std::vector<glm::quat> rotations;          // Local rotation
    std::vector<glm::vec3> scales;             // Local scale

    // === COLD DATA (hierarchy, rarely changes) ===
    std::vector<int32_t> parentIndices;        // -1 = root entity
    std::vector<uint8_t> dirtyFlags;           // 1 = needs recompute

    // === RENDERING LINK (Hybrid B+C approach) ===
    std::vector<MeshID> meshIDs;               // Which mesh to render (INVALID = none)

    // === SPATIAL PARTITIONING (Planetside-style, for scaling) ===
    std::vector<CellID> cellAssignments;       // Which world cell (future use)

    // === NAMED ENTITY LOOKUP (quick access to player, mech, etc.) ===
    std::unordered_map<std::string, TransformID> namedEntities;

    // Capacity management
    size_t count = 0;
    size_t capacity = 0;
};
```

### Hybrid B+C Architecture Explained

This design combines **Option B** (TransformSystem-centric) with **Option C** (flexible mapping):

```
┌─────────────────────────────────────────────────────────────────┐
│                    TransformSystem (owns all data)              │
├─────────────────────────────────────────────────────────────────┤
│ Index:        [0]      [1]       [2]       [3]       [4]       │
│ positions:    player   mech      arm       weapon    tree      │
│ rotations:    ...      ...       ...       ...       ...       │
│ meshIDs:      m_human  m_mech    m_arm     m_gun     m_tree    │
│ parentIdx:    -1       -1        1         2         -1        │
│ cellAssign:   cell_7   cell_7    cell_7    cell_7    cell_12   │
├─────────────────────────────────────────────────────────────────┤
│ namedEntities: {"player" → 0, "mech_body" → 1}                 │
└─────────────────────────────────────────────────────────────────┘
                              ↓
              MeshSystem (stores actual vertex data)
              meshes[m_human], meshes[m_mech], meshes[m_tree]...
```

**Why this works for your mech game:**
- Iterate transforms for batch updates (DOD)
- Multiple transforms can share same MeshID (instancing)
- Named lookup for important entities (player, current mech)
- Spatial cells ready for Planetside-style interest management

---

## Hierarchy Model

### Flat Array with Parent Indices

Instead of tree pointers, we store parent relationships as indices:

```
Entity:        [0]    [1]    [2]    [3]    [4]
               Mech   Torso  Arm    Weapon Player
ParentIndex:   -1     0      1      2      0
               root   →Mech  →Torso →Arm   →Mech (in cockpit)
```

### Topological Sort for Update Order

Entities must be sorted so parents update before children:

```cpp
// Update in order: roots first, then depth-1, depth-2, etc.
// This allows single-pass matrix computation
for (size_t i = 0; i < count; ++i) {
    if (dirtyFlags[i]) {
        computeWorldMatrix(i);
    }
}
```

### Re-parenting (entering/exiting mech)

```cpp
void setParent(EntityID child, EntityID newParent) {
    // 1. Store current world transform
    glm::mat4 currentWorld = worldMatrices[child];

    // 2. Update parent index
    parentIndices[child] = newParent;

    // 3. Compute new local transform relative to new parent
    if (newParent >= 0) {
        glm::mat4 parentInverse = glm::inverse(worldMatrices[newParent]);
        // Decompose (parentInverse * currentWorld) to get new local
    }

    // 4. Mark dirty
    markDirtyRecursive(child);
}
```

---

## Matrix Computation

### Single Entity (reference implementation)

```cpp
void computeWorldMatrix(size_t index) {
    // Build local matrix: T * R * S
    glm::mat4 local = glm::translate(glm::mat4(1.0f), positions[index])
                    * glm::mat4_cast(rotations[index])
                    * glm::scale(glm::mat4(1.0f), scales[index]);

    // Apply parent transform if exists
    int32_t parent = parentIndices[index];
    if (parent >= 0) {
        worldMatrices[index] = worldMatrices[parent] * local;
    } else {
        worldMatrices[index] = local;
    }

    dirtyFlags[index] = 0;
}
```

### Batch SIMD (optimized for roots)

```cpp
// Process 4 root transforms at once using SSE
void computeWorldMatricesSIMD_Roots(size_t start, size_t count) {
    // Load 4 positions: {x0,x1,x2,x3}, {y0,y1,y2,y3}, {z0,z1,z2,z3}
    // Load 4 quaternions
    // Load 4 scales
    // Compute 4 matrices in parallel
    // Store 4 results
}
```

---

## GPU Integration

### Push Constants for MVP

```cpp
struct PushConstants {
    glm::mat4 mvp;  // model * view * projection
};

// In render loop:
for (size_t i = 0; i < meshCount; ++i) {
    PushConstants push;
    push.mvp = projection * view * transformSystem.worldMatrices[i];

    vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT,
                       0, sizeof(PushConstants), &push);
    meshes[i].draw(cmd);
}
```

### Instanced Rendering (future optimization)

For many identical meshes (bullets, particles):

```cpp
// Upload all world matrices to SSBO
// Draw instanced with gl_InstanceIndex to fetch matrix
```

---

## API Design

### Creating/Destroying Transforms

```cpp
TransformID createTransform();
void destroyTransform(TransformID id);
```

### Modifying Transforms

```cpp
void setPosition(TransformID id, const glm::vec3& pos);
void setRotation(TransformID id, const glm::quat& rot);
void setScale(TransformID id, const glm::vec3& scale);
void setParent(TransformID id, TransformID parent);

// Convenience
void translate(TransformID id, const glm::vec3& delta);
void rotate(TransformID id, const glm::quat& delta);
```

### Querying Transforms

```cpp
const glm::mat4& getWorldMatrix(TransformID id) const;
glm::vec3 getWorldPosition(TransformID id) const;
glm::quat getWorldRotation(TransformID id) const;
```

### System Update

```cpp
void updateDirtyTransforms();  // Call once per frame
```

---

## Memory Budget (example: 10,000 entities)

| Array | Size per Entity | Total |
|-------|-----------------|-------|
| positions | 12 bytes | 120 KB |
| rotations | 16 bytes | 160 KB |
| scales | 12 bytes | 120 KB |
| worldMatrices | 64 bytes | 640 KB |
| parentIndices | 4 bytes | 40 KB |
| dirtyFlags | 1 byte | 10 KB |
| **Total** | ~109 bytes | **~1.09 MB** |

This easily fits in L3 cache for batch processing!

---

## Implementation Phases

### Phase 1: Basic Transforms (no hierarchy)
- [ ] TransformSystem class with SoA storage
- [ ] Create/destroy transforms
- [ ] Set position/rotation/scale
- [ ] Compute world matrices (single-threaded)
- [ ] Push constants in shader

### Phase 2: Hierarchy Support
- [ ] Parent indices array
- [ ] Dirty flag propagation
- [ ] Topological sort for update order
- [ ] Re-parenting API

### Phase 3: Optimizations
- [ ] SIMD matrix computation
- [ ] Batch GPU upload
- [ ] Frustum culling integration

### Phase 4: Advanced
- [ ] Instanced rendering with SSBO
- [ ] Transform interpolation for physics
- [ ] LOD integration

---

## File Structure

```
engine/
├── ecs/
│   ├── transform_system.hpp    // TransformSystem class
│   ├── transform_system.cpp    // Implementation
│   └── transform_types.hpp     // TransformID, data structs
└── renderer/
    └── renderer.cpp            // Updated to use transforms
```

---

---

## Planetside-Style Spatial Cells (Future Scaling)

For planetary-scale games with thousands of entities, spatial partitioning is essential.

### Cell-Based Interest Management

```cpp
struct WorldCell {
    CellID id;
    glm::ivec3 coord;              // Grid coordinates
    std::vector<TransformID> entities;  // Entities in this cell
};

class SpatialGrid {
    std::unordered_map<CellID, WorldCell> cells;
    float cellSize = 100.0f;       // Meters per cell

    CellID getCellID(const glm::vec3& worldPos) {
        int x = static_cast<int>(worldPos.x / cellSize);
        int y = static_cast<int>(worldPos.y / cellSize);
        int z = static_cast<int>(worldPos.z / cellSize);
        return hashCoord(x, y, z);
    }
};
```

### Update Priority (Planetside approach)

```cpp
// Near player: 60Hz full updates
// Medium distance: 10Hz updates
// Far distance: 2Hz updates
// Very far: position only, no rendering

void updateWithPriority(TransformID playerID) {
    glm::vec3 playerPos = positions[playerID];

    for (size_t i = 0; i < count; ++i) {
        float dist = glm::distance(positions[i], playerPos);

        if (dist < 50.0f) {
            // Full update every frame
            updateTransform(i);
        } else if (dist < 200.0f && frameCount % 6 == 0) {
            // ~10Hz update
            updateTransform(i);
        } else if (dist < 500.0f && frameCount % 30 == 0) {
            // ~2Hz update
            updateTransform(i);
        }
        // Beyond 500m: skip update entirely
    }
}
```

### Render Culling by Cell

```cpp
void renderVisibleCells(const Frustum& frustum, CellID playerCell) {
    // Get cells within render distance
    auto nearbyCells = grid.getCellsInRadius(playerCell, renderDistance);

    for (CellID cellID : nearbyCells) {
        if (!frustum.intersects(grid.getCellBounds(cellID))) continue;

        // Render all entities in visible cell
        for (TransformID id : cells[cellID].entities) {
            if (meshIDs[id] != INVALID_MESH) {
                renderEntity(id);
            }
        }
    }
}
```

---

## References

- [Culling the Battlefield - DICE GDC 2011](https://www.ea.com/frostbite/news/culling-the-battlefield-data-oriented-design-in-practice)
- [Introduction to DOD - Frostbite](https://www.ea.com/frostbite/news/introduction-to-data-oriented-design)
- [ForgeLight Engine - Wikipedia](https://en.wikipedia.org/wiki/ForgeLight)
- [Entity-Component-Worker Architecture](https://www.gamedeveloper.com/programming/the-entity-component-worker-architecture-and-its-use-on-massive-online-games)
- [Improbable - Intimacy at Scale](https://www.improbable.io/news/intimacy-at-scale-building-an-architecture-for-density)
- Mike Acton's "Data-Oriented Design and C++"
