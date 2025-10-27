# Vulkan Graphics Playground

A collection of focused examples for learning Vulkan and graphics programming concepts. Each file demonstrates a specific concept with hands-on experimentation.

## Quick Start

```bash
# Build any example
make triangle
./triangle

# Or try other examples
make lighting && ./lighting
make textures && ./textures
make instancing && ./instancing
make quad && ./quad
```

## Learning Path

### 1. **triangle.cpp** - Vulkan Basics
**Start here!** Learn the fundamentals:
- Basic Vulkan setup (instance, device, swap chain)
- Vertex buffers and data layout
- Graphics pipeline creation
- Command buffers and render loop
- Basic vertex/fragment shaders

**Key Concepts:**
- VkBuffer creation and memory allocation
- Pipeline state objects
- Render passes and framebuffers

### 2. **quad.cpp** - Index Buffers
Build on triangle knowledge:
- Memory-efficient geometry with index buffers
- `vkCmdDrawIndexed` vs `vkCmdDraw`
- UV coordinate setup for texturing
- Understanding vertex reuse

**Key Concepts:**
- Index buffer creation and binding
- Memory efficiency (4 vertices + 6 indices vs 6 vertices)
- Texture coordinate preparation

### 3. **textures.cpp** - Texture Mapping
Learn texture system:
- Loading images as Vulkan textures
- UV coordinate manipulation
- Texture filtering (nearest vs linear)
- Sampler configuration
- Descriptor sets for texture binding

**Key Concepts:**
- VkImage and VkImageView creation
- Texture samplers and filtering modes
- Descriptor set layouts
- Interactive UV manipulation

**Controls:**
- `1/2` - Switch filter modes
- `+/-` - Scale UV coordinates  
- `Arrow keys` - Offset UV coordinates
- `U` - Toggle UV debug visualization

### 4. **lighting.cpp** - Lighting Models
Understand illumination:
- Phong lighting model (ambient + diffuse + specular)
- Lambert shading (diffuse only)
- Normal vectors and lighting calculations
- Uniform buffers for lighting parameters
- Interactive light positioning

**Key Concepts:**
- Normal vector handling
- Lighting calculations in shaders
- Uniform buffer objects (UBO)
- Real-time parameter adjustment

**Controls:**
- `1` - Toggle Phong/Lambert shading
- `+/-` - Adjust ambient light
- `Arrow keys` - Move light source

### 5. **instancing.cpp** - Performance Optimization
Master efficient rendering:
- Instanced rendering for thousands of objects
- Per-instance vertex attributes
- Memory layout optimization
- Performance comparison vs individual draws
- Real-time animation of instances

**Key Concepts:**
- `vkCmdDrawInstanced` usage
- Instance data buffers
- Per-instance attributes in shaders
- Performance profiling and optimization

**Controls:**
- `Space` - Toggle animation
- `+/-` - Adjust animation speed
- `1-5` - Change instance count (100-5000)
- `P` - Toggle performance stats

## Concepts Covered

### Graphics Pipeline
- Vertex input and attributes
- Vertex and fragment shaders
- Rasterization and blending
- Render passes and subpasses

### Memory Management
- Buffer creation and allocation
- Staging buffers for data transfer
- Memory types and properties
- Efficient data layout

### Rendering Techniques
- Indexed vs non-indexed rendering
- Instanced rendering for performance
- Texture mapping and filtering
- Lighting and shading models

### Vulkan-Specific
- Descriptor sets and layouts
- Command buffer recording
- Synchronization primitives
- Swap chain management

## Tips for Learning

1. **Start Simple**: Begin with `triangle.cpp` even if it seems basic
2. **Experiment**: Modify vertex data, colors, and parameters
3. **Read Comments**: Each file has detailed explanations
4. **Compare Performance**: Use instancing to see dramatic performance gains
5. **Visualize**: Use the interactive controls to understand concepts

## Building and Running

Requirements:
- Vulkan SDK installed
- GLFW development libraries
- C++17 compatible compiler

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt install vulkan-sdk libglfw3-dev

# Build specific examples
make triangle
make lighting
make textures
make instancing
make quad

# Clean build files
make clean

# Show all available targets
make help
```

## Next Steps

After mastering these concepts:

1. **Advanced Textures**: Mipmapping, texture arrays, cubemaps
2. **Advanced Lighting**: Shadow mapping, deferred rendering
3. **Compute Shaders**: GPU compute for non-graphics tasks
4. **Post-Processing**: Screen-space effects and filters
5. **3D Geometry**: Loading models, transformations, cameras
6. **Optimization**: GPU-driven rendering, indirect drawing

## Troubleshooting

**Vulkan validation layers not found:**
- Install Vulkan SDK properly
- Check environment variables

**Black screen on startup:**
- Shader compilation might have failed
- Check console output for errors

**Performance issues:**
- Try smaller instance counts in instancing example
- Check GPU compatibility

## Resources for Further Learning

- [Vulkan Tutorial](https://vulkan-tutorial.com/)
- [Vulkan Specification](https://www.vulkan.org/spec)
- [Graphics Programming Resources](https://github.com/GraphicsProgramming/resources)
- [Real-Time Rendering Book](http://www.realtimerendering.com/)

Happy learning! 🎮✨