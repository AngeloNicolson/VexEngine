Instanced Rendering

OVERVIEW
Instanced rendering is a GPU technique that allows rendering multiple copies of the same geometry with different parameters (transforms, colors, etc.) in a single draw call. This dramatically reduces CPU overhead and improves performance when rendering many similar objects.

PROBLEM SOLVED
Traditional rendering requires one draw call per object:
  for(auto& object : objects) {
    setTransform(object.transform);
    setMaterial(object.material);
    draw(object.mesh);  // Expensive CPU->GPU call
  }

Result: CPU becomes bottleneck with thousands of draw calls

INSTANCED SOLUTION
Single draw call for multiple instances:
  setMesh(grassMesh);
  setInstanceData(grassTransforms, grassCount);
  drawInstanced(grassMesh, grassCount);  // One call for 10,000 grass objects

Result: GPU processes all instances in parallel

TYPES OF INSTANCING

Hardware Instancing:
- Uses built-in GPU instancing features
- gl_InstanceID in vertex shader
- Instance data passed via vertex attributes
- Best performance for identical geometry

Geometry Instancing:
- Generate multiple copies in geometry shader
- Good for simple procedural variations
- Limited by geometry shader throughput

Indirect Instancing:
- Instance parameters stored in GPU buffers
- GPU can cull instances before rendering
- Enables GPU-driven rendering pipelines

IMPLEMENTATION STRATEGIES

Vertex Attribute Approach:
struct PerInstanceData {
  glm::mat4 modelMatrix;
  glm::vec4 color;
  float scale;
};

// Upload instance data as vertex attributes
// Vertex shader accesses via gl_InstanceID

Uniform Buffer Approach:
- Store instance data in uniform buffer
- Index with gl_InstanceID in shader
- Limited by UBO size constraints

Storage Buffer Approach:
- Use SSBO for large instance counts
- No size limitations of UBOs
- Requires more modern OpenGL/Vulkan

VULKAN IMPLEMENTATION

Instance Buffer Creation:
VkBuffer instanceBuffer;
VkDeviceMemory instanceMemory;

// Create buffer for instance data
VkBufferCreateInfo bufferInfo = {
  .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
  .size = sizeof(InstanceData) * maxInstances,
  .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
  .sharingMode = VK_SHARING_MODE_EXCLUSIVE
};

Vertex Input Setup:
// Regular vertex attributes (position, normal, UV)
VkVertexInputAttributeDescription vertexAttribs[3] = {...};

// Instance attributes (transform, color)  
VkVertexInputAttributeDescription instanceAttribs[2] = {
  {3, 1, VK_FORMAT_R32G32B32A32_SFLOAT, 0},      // Transform row 1
  {4, 1, VK_FORMAT_R32G32B32A32_SFLOAT, 16},     // Transform row 2
  // ... etc
};

VkVertexInputBindingDescription bindings[2] = {
  {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX},     // Per-vertex
  {1, sizeof(InstanceData), VK_VERTEX_INPUT_RATE_INSTANCE} // Per-instance
};

Draw Command:
vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &vertexOffset);
vkCmdBindVertexBuffers(cmd, 1, 1, &instanceBuffer, &instanceOffset);
vkCmdDrawIndexed(cmd, indexCount, instanceCount, 0, 0, 0);

DOD INTEGRATION

Component-Based Instance Data:
struct TransformComponent { glm::mat4 matrix; };
struct ColorComponent { glm::vec4 color; };

// Gather instance data from ECS
std::vector<InstanceData> instances;
for(Entity e : query<Transform, Color, StaticMesh>()) {
  InstanceData data;
  data.transform = getComponent<Transform>(e).matrix;
  data.color = getComponent<Color>(e).color;
  instances.push_back(data);
}

// Upload and render in batch
updateInstanceBuffer(instances);
drawInstanced(instances.size());

Archetype-Based Batching:
// All entities with same components can be batched
for(auto& archetype : archetypes) {
  if(archetype.matches<Transform, StaticMesh>()) {
    renderInstancedArchetype(archetype);
  }
}

PERFORMANCE OPTIMIZATIONS

Frustum Culling:
- Cull instances on GPU using compute shader
- Write visible instances to indirect draw buffer
- Avoid CPU-GPU sync for culling results

Level of Detail (LOD):
- Different mesh detail levels based on distance
- Group instances by LOD level
- Batch render each LOD group separately

Sorting and Batching:
- Sort instances by material/texture
- Minimize state changes between draws  
- Use bindless textures for texture arrays

Memory Layout:
- Structure of Arrays for better cache usage
- Hot/cold data separation (frequently vs. rarely changing)
- Align data to cache line boundaries

GPU-DRIVEN RENDERING

Indirect Drawing:
struct DrawElementsIndirectCommand {
  uint32_t count;      // Index count
  uint32_t instanceCount; // Instance count  
  uint32_t firstIndex;
  uint32_t baseVertex;
  uint32_t baseInstance;
};

// GPU fills draw commands based on visibility
computeShader_generateDrawCommands();
vkCmdDrawIndexedIndirect(cmd, indirectBuffer, 0, drawCount, stride);

GPU Culling Pipeline:
1. Frustum cull instances (compute shader)
2. Occlusion cull remaining instances  
3. Generate draw commands for visible instances
4. Render using indirect draws

COMMON PATTERNS

Grass/Foliage Rendering:
- Thousands of grass blades/leaves
- Simple geometry, varied transforms
- Wind animation in vertex shader
- Alpha testing for complex shapes

Particle Systems:
- Large numbers of similar particles
- Instance data includes position, velocity, age
- GPU simulation in compute shaders
- Instanced billboards for rendering

UI Elements:
- Many similar UI components (buttons, icons)
- Instance data for position, size, texture atlas coords
- Single instanced quad with texture sampling

Building/City Rendering:
- Repeated building types with variations
- Instance data for transform, texture variations
- LOD switching based on camera distance

PERFORMANCE METRICS

Bottleneck Identification:
- CPU-bound: Many small draw calls
- GPU-bound: Complex shaders or high resolution
- Memory-bound: Large textures or vertex data

Profiling Tips:
- Measure draw call reduction
- Monitor GPU occupancy
- Check memory bandwidth usage
- Verify vertex shader efficiency

Optimization Targets:
- <100 draw calls per frame ideal
- >1000 instances per draw call beneficial  
- Minimize state changes between draws
- Balance instance data size vs. shader complexity