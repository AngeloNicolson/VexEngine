# OBJ Loader Implementation Plan

## Goal
Load .obj 3D model files into our SoA Mesh system.

---

## Key Concept: Indexed to Flat

OBJ files use **indices** to reference vertices:
```
v 0.0 1.0 0.0    # vertex 1
v -1.0 0.0 0.0   # vertex 2
v 1.0 0.0 0.0    # vertex 3

f 1 2 3          # "make triangle from vertex 1, 2, 3"
```

Our Mesh uses **flat arrays**:
```cpp
positions[0] = (0.0, 1.0, 0.0)   // copied from vertex 1
positions[1] = (-1.0, 0.0, 0.0)  // copied from vertex 2
positions[2] = (1.0, 0.0, 0.0)   // copied from vertex 3
```

**Unpacking** = looking up each index and copying the actual vertex data into flat arrays.

---

## API Design

```cpp
// File: engine/loader/obj_loader.hpp

namespace GameEngine::Loader
{
    Mesh loadOBJ(Graphics::VulkanDevice& device, const std::string& filepath);
}
```

---

## Implementation Steps

### Step 1: Create files
- [ ] `engine/loader/obj_loader.hpp` - function declaration
- [ ] `engine/loader/obj_loader.cpp` - implementation

### Step 2: Parse OBJ file
- [ ] Open file, read line by line
- [ ] Parse `v` lines → store in `std::vector<glm::vec3> tempPositions`
- [ ] Parse `vt` lines → store in `std::vector<glm::vec2> tempUVs`
- [ ] Parse `vn` lines → store in `std::vector<glm::vec3> tempNormals` (for later)
- [ ] Parse `f` lines → store indices for unpacking

### Step 3: Unpack indices into flat arrays
- [ ] For each face, look up vertex indices
- [ ] Copy position/uv data into flat output arrays
- [ ] Handle `f v/vt/vn` format (vertex/uv/normal indices)

### Step 4: Handle mismatches
- [ ] Colors: OBJ has none → fill with default white `(1,1,1)`
- [ ] Normals: Skip for now (no lighting yet)
- [ ] UVs: Some OBJ files don't have them → fill with `(0,0)`

### Step 5: Create and return Mesh
- [ ] Create Mesh with device
- [ ] Set positions, colors, uvs
- [ ] Upload to GPU
- [ ] Return mesh

---

## OBJ Format Reference

```
# Comment
v x y z          # vertex position
vt u v           # texture coordinate
vn x y z         # vertex normal

f v1 v2 v3                    # face (positions only)
f v1/vt1 v2/vt2 v3/vt3        # face (positions + UVs)
f v1/vt1/vn1 v2/vt2/vn2 ...   # face (positions + UVs + normals)
f v1//vn1 v2//vn2 ...         # face (positions + normals, no UVs)
```

Note: OBJ indices are **1-based** (start at 1, not 0)!

---

## Test Plan
- [ ] Find or create simple .obj file (cube, sphere)
- [ ] Load and render it
- [ ] Verify correct orientation and scale
