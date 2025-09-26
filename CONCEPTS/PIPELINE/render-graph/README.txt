Render Graph

OVERVIEW
A render graph is a dependency-based rendering system that automatically manages render passes, resource allocation, and execution order. It enables complex rendering pipelines while optimizing GPU memory usage and eliminating redundant operations.

TRADITIONAL RENDERING PROBLEMS

Manual Resource Management:
- Developers manually create/destroy render targets
- Easy to leak GPU memory or use resources inefficiently
- Complex dependency chains are error-prone

Fixed Pipeline Order:
- Rigid execution order difficult to modify
- Adding new passes requires extensive refactoring
- Conditional rendering paths are complex to manage

Resource Conflicts:
- Multiple passes may conflict on resource usage
- Difficult to optimize memory reuse
- GPU stalls from incorrect synchronization

RENDER GRAPH BENEFITS

Automatic Resource Management:
- Graph determines optimal resource lifetimes
- Automatic memory reuse between passes
- GPU memory allocation optimization

Dependency Resolution:
- Graph automatically determines execution order
- Parallel execution where possible
- Eliminates unnecessary synchronization

Easy Pipeline Modification:
- Add/remove passes without refactoring
- Conditional passes based on settings
- Runtime optimization and culling

CORE CONCEPTS

Render Pass:
- Atomic unit of GPU work
- Declares inputs and outputs
- Contains GPU commands to execute

Resource:
- Textures, buffers, render targets
- Virtual until graph execution
- Automatically allocated/deallocated

Dependency Edge:
- Connection between passes
- Represents data flow
- Determines execution order

IMPLEMENTATION STRUCTURE

Pass Declaration Phase:
RenderGraph graph;

// Declare passes and their requirements
auto shadowPass = graph.addPass("ShadowMapping", 
  [&](RenderGraphBuilder& builder) {
    builder.write(shadowMap, RG_RESOURCE_STATE_DEPTH_WRITE);
    builder.read(sceneGeometry);
  },
  [=](const RenderGraphResources& resources, CommandBuffer& cmd) {
    // Execute shadow rendering
    renderShadows(cmd, resources.get(shadowMap));
  }
);

auto lightingPass = graph.addPass("DeferredLighting",
  [&](RenderGraphBuilder& builder) {
    builder.read(gBuffer);
    builder.read(shadowMap);
    builder.write(lightBuffer, RG_RESOURCE_STATE_RENDER_TARGET);
  },
  [=](const RenderGraphResources& resources, CommandBuffer& cmd) {
    // Execute lighting calculations
    renderLighting(cmd, resources.get(gBuffer), resources.get(shadowMap));
  }
);

Compilation Phase:
// Graph analyzes dependencies and optimizes
graph.compile();

Execution Phase:
// Graph executes passes in optimal order
graph.execute(commandBuffer);

RESOURCE MANAGEMENT

Virtual Resources:
struct RenderGraphResource {
  ResourceHandle handle;
  ResourceDesc description;
  uint32_t version;
  bool imported;  // External resource vs. graph-managed
  
  uint32_t firstUsedPass;
  uint32_t lastUsedPass;
};

Resource Aliasing:
- Multiple virtual resources can share same physical memory
- Only if lifetimes don't overlap
- Dramatically reduces memory usage

Memory Pool Management:
class ResourcePool {
private:
  std::vector<PhysicalResource> textures;
  std::vector<PhysicalResource> buffers;
  
public:
  PhysicalResource* allocate(const ResourceDesc& desc, uint32_t lifetime) {
    // Find compatible resource that's not in use
    for(auto& resource : getPool(desc.type)) {
      if(resource.isCompatible(desc) && !resource.inUse(lifetime)) {
        resource.setLifetime(lifetime);
        return &resource;
      }
    }
    
    // Create new resource if none available
    return createNewResource(desc);
  }
};

DEPENDENCY ANALYSIS

Topological Sort:
// Determine execution order
std::vector<PassID> sortedPasses;

void topologicalSort() {
  std::vector<int> inDegree(passes.size(), 0);
  
  // Calculate in-degrees
  for(const auto& pass : passes) {
    for(const auto& input : pass.inputs) {
      inDegree[pass.id]++;
    }
  }
  
  std::queue<PassID> queue;
  for(int i = 0; i < passes.size(); i++) {
    if(inDegree[i] == 0) {
      queue.push(i);
    }
  }
  
  while(!queue.empty()) {
    PassID current = queue.front();
    queue.pop();
    sortedPasses.push_back(current);
    
    for(const auto& output : passes[current].outputs) {
      for(const auto& dependent : output.dependents) {
        inDegree[dependent]--;
        if(inDegree[dependent] == 0) {
          queue.push(dependent);
        }
      }
    }
  }
}

Pass Culling:
// Remove passes that don't contribute to final output
void cullUnusedPasses() {
  std::set<PassID> reachablePasses;
  
  // Start from output passes
  for(const auto& outputPass : getOutputPasses()) {
    markReachable(outputPass, reachablePasses);
  }
  
  // Remove unreachable passes
  passes.erase(
    std::remove_if(passes.begin(), passes.end(),
      [&](const Pass& pass) { return reachablePasses.find(pass.id) == reachablePasses.end(); }),
    passes.end()
  );
}

SYNCHRONIZATION

Barrier Insertion:
// Insert GPU barriers between passes automatically
struct BarrierInfo {
  ResourceHandle resource;
  ResourceState oldState;
  ResourceState newState;
  PipelineStage srcStage;
  PipelineStage dstStage;
};

void insertBarriers(CommandBuffer& cmd, const Pass& prevPass, const Pass& nextPass) {
  for(const auto& output : prevPass.outputs) {
    for(const auto& input : nextPass.inputs) {
      if(output.resource == input.resource && output.state != input.state) {
        BarrierInfo barrier{
          .resource = output.resource,
          .oldState = output.state,
          .newState = input.state,
          .srcStage = prevPass.pipelineStage,
          .dstStage = nextPass.pipelineStage
        };
        cmd.barrier(barrier);
      }
    }
  }
}

VULKAN INTEGRATION

Resource Creation:
VkImage createTransientImage(const ImageDesc& desc, uint32_t lifetime) {
  VkImageCreateInfo createInfo = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
    .imageType = desc.type,
    .format = desc.format,
    .extent = desc.extent,
    .usage = desc.usage
  };
  
  VkImage image;
  vkCreateImage(device, &createInfo, nullptr, &image);
  
  // Allocate from transient memory pool
  VkMemoryRequirements memReqs;
  vkGetImageMemoryRequirements(device, image, &memReqs);
  
  VkDeviceMemory memory = transientAllocator.allocate(memReqs, lifetime);
  vkBindImageMemory(device, image, memory, 0);
  
  return image;
}

Command Buffer Generation:
void execute(VkCommandBuffer cmd) {
  for(PassID passId : executionOrder) {
    const auto& pass = passes[passId];
    
    // Transition resources to required states
    insertResourceBarriers(cmd, pass);
    
    // Begin render pass if needed
    if(pass.type == PassType::Graphics) {
      beginRenderPass(cmd, pass);
    }
    
    // Execute pass
    pass.execute(cmd, resourceManager);
    
    // End render pass
    if(pass.type == PassType::Graphics) {
      vkCmdEndRenderPass(cmd);
    }
  }
}

ADVANCED FEATURES

Conditional Passes:
auto shadowPass = graph.addPass("ShadowMapping",
  [&](RenderGraphBuilder& builder) {
    if(shadowsEnabled) {
      builder.write(shadowMap);
    }
  }
);

Compute Integration:
auto computePass = graph.addPass("ParticleSimulation",
  [&](RenderGraphBuilder& builder) {
    builder.readWrite(particleBuffer, RG_RESOURCE_STATE_STORAGE_BUFFER);
  },
  [=](const RenderGraphResources& resources, CommandBuffer& cmd) {
    vkCmdDispatch(cmd.vk(), workGroupsX, workGroupsY, workGroupsZ);
  }
);

Multi-Frame Resources:
// Resources that persist across frames
auto historyBuffer = graph.importResource("HistoryBuffer", prevFrameBuffer);

GPU-Driven Culling Integration:
auto cullingPass = graph.addPass("GPUCulling",
  [&](RenderGraphBuilder& builder) {
    builder.read(objectBuffer);
    builder.write(visibilityBuffer);
    builder.write(indirectDrawBuffer);
  }
);

DEBUGGING AND VISUALIZATION

Graph Visualization:
// Generate DOT file for Graphviz
void exportGraphviz(const std::string& filename) {
  std::ofstream file(filename);
  file << "digraph RenderGraph {\n";
  
  for(const auto& pass : passes) {
    file << "  " << pass.name << " [shape=box];\n";
  }
  
  for(const auto& pass : passes) {
    for(const auto& input : pass.inputs) {
      file << "  " << input.producer << " -> " << pass.name << ";\n";
    }
  }
  
  file << "}\n";
}

Resource Tracking:
// Track resource usage over time
struct ResourceUsage {
  std::string name;
  size_t memorySize;
  uint32_t firstFrame;
  uint32_t lastFrame;
};

Performance Profiling:
// Measure pass execution times
struct PassProfile {
  std::string name;
  float gpuTime;
  float cpuTime;
  size_t memoryUsed;
};

COMMON PATTERNS

Deferred Rendering:
GBuffer Pass -> Lighting Pass -> Post Processing -> Present

Shadow Mapping:
Shadow Pass -> Main Geometry -> Lighting (reads shadows) -> Present

Temporal Effects:
Previous Frame -> Temporal Pass -> Current Frame -> History Update

Multi-View Rendering:
Geometry Pass (multiple views) -> Lighting Pass -> Composite -> Present

PERFORMANCE CONSIDERATIONS

Memory Bandwidth:
- Minimize render target sizes
- Use appropriate formats for each pass
- Consider tiled rendering on mobile

GPU Occupancy:
- Balance compute and graphics workloads
- Overlap passes where possible
- Minimize idle GPU time

CPU Overhead:
- Cache compiled graphs between frames
- Minimize dynamic graph changes
- Use efficient data structures