Frame Pacing and Timing

OVERVIEW
Frame pacing ensures consistent frame delivery to displays, minimizing stutter and maintaining smooth animation. This involves careful timing of CPU and GPU work, synchronization with display refresh rates, and adaptive quality systems.

FRAME TIMING FUNDAMENTALS

Display Refresh Rates:
- 60Hz: 16.67ms per frame
- 120Hz: 8.33ms per frame  
- 144Hz: 6.94ms per frame
- Variable refresh (G-Sync/FreeSync): Adaptive timing

VSync and Display Synchronization:
- VSync prevents screen tearing
- CPU/GPU must complete work before display refresh
- Missing VSync window causes frame drops

Frame Pipeline Latency:
CPU Frame N -> GPU Frame N-1 -> Display Frame N-2
Total latency: 2-3 frames from input to display

FRAME PACING STRATEGIES

Fixed Timestep:
- Game logic runs at fixed intervals (e.g., 60Hz)
- Rendering interpolates between game states
- Consistent simulation regardless of display rate

void gameLoop() {
  const float FIXED_TIMESTEP = 1.0f / 60.0f;
  float accumulator = 0.0f;
  
  while(running) {
    float deltaTime = getFrameDelta();
    accumulator += deltaTime;
    
    // Fixed timestep updates
    while(accumulator >= FIXED_TIMESTEP) {
      updateGameLogic(FIXED_TIMESTEP);
      accumulator -= FIXED_TIMESTEP;
    }
    
    // Interpolated rendering
    float interpolation = accumulator / FIXED_TIMESTEP;
    render(interpolation);
  }
}

Variable Timestep:
- Game logic adapts to actual frame time
- Simpler implementation
- Can cause instability in physics/animation

void gameLoop() {
  while(running) {
    float deltaTime = getFrameDelta();
    updateGameLogic(deltaTime);
    render();
  }
}

ADAPTIVE QUALITY SYSTEMS

Dynamic Resolution Scaling:
class DynamicResolution {
private:
  float targetFrameTime = 16.67f; // 60 FPS
  float currentScale = 1.0f;
  
public:
  void updateScale(float frameTime) {
    if(frameTime > targetFrameTime * 1.1f) {
      currentScale = std::max(0.5f, currentScale - 0.1f);
    } else if(frameTime < targetFrameTime * 0.9f) {
      currentScale = std::min(1.0f, currentScale + 0.05f);
    }
  }
  
  glm::ivec2 getScaledResolution(glm::ivec2 baseResolution) {
    return glm::ivec2(baseResolution.x * currentScale, 
                      baseResolution.y * currentScale);
  }
};

Level of Detail Adjustment:
- Reduce geometry complexity when frame rate drops
- Lower texture quality for distant objects
- Disable expensive effects during heavy scenes

Culling Adaptation:
- Tighten frustum culling when GPU bound
- Reduce draw distances for better performance
- Skip shadow updates for distant lights

TIMING MEASUREMENT

High-Resolution Timing:
#include <chrono>

class FrameTimer {
private:
  std::chrono::high_resolution_clock::time_point lastTime;
  float smoothedDelta = 0.0f;
  
public:
  float getDelta() {
    auto currentTime = std::chrono::high_resolution_clock::now();
    float delta = std::chrono::duration<float>(currentTime - lastTime).count();
    lastTime = currentTime;
    
    // Smooth delta to reduce jitter
    smoothedDelta = smoothedDelta * 0.9f + delta * 0.1f;
    return smoothedDelta;
  }
};

GPU Timing:
// Vulkan GPU timestamps
void insertTimestamp(VkCommandBuffer cmd, VkQueryPool queryPool, uint32_t query) {
  vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queryPool, query);
}

float getGPUTime(VkDevice device, VkQueryPool queryPool, uint32_t startQuery, uint32_t endQuery) {
  uint64_t timestamps[2];
  vkGetQueryPoolResults(device, queryPool, startQuery, 2, sizeof(timestamps), 
                       timestamps, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
  
  VkPhysicalDeviceProperties props;
  vkGetPhysicalDeviceProperties(physicalDevice, &props);
  
  float nanosPerTick = props.limits.timestampPeriod;
  return (timestamps[1] - timestamps[0]) * nanosPerTick / 1000000.0f; // Convert to ms
}

FRAME SYNCHRONIZATION

Triple Buffering:
- Three frame buffers in rotation
- Reduces input latency compared to double buffering
- Allows GPU to work ahead without blocking

Frame Fence Management:
class FrameFenceManager {
private:
  std::array<VkFence, 3> frameFences;
  uint32_t currentFrame = 0;
  
public:
  void waitForFrame() {
    vkWaitForFences(device, 1, &frameFences[currentFrame], VK_TRUE, UINT64_MAX);
    vkResetFences(device, 1, &frameFences[currentFrame]);
  }
  
  void submitFrame(VkQueue queue, VkCommandBuffer cmd) {
    VkSubmitInfo submitInfo = {
      .commandBufferCount = 1,
      .pCommandBuffers = &cmd
    };
    
    vkQueueSubmit(queue, 1, &submitInfo, frameFences[currentFrame]);
    currentFrame = (currentFrame + 1) % 3;
  }
};

VARIABLE REFRESH RATE SUPPORT

G-Sync/FreeSync Integration:
- Enable adaptive sync in window creation
- Let GPU timing drive display refresh
- Monitor actual refresh rate achieved

void enableAdaptiveSync(GLFWwindow* window) {
  glfwSwapInterval(0); // Disable fixed VSync
  
  // Check for adaptive sync extension
  if(glfwExtensionSupported("WGL_EXT_swap_control_tear") ||
     glfwExtensionSupported("GLX_EXT_swap_control_tear")) {
    glfwSwapInterval(-1); // Enable adaptive sync
  }
}

Frame Rate Targeting:
class FrameRateController {
private:
  float targetFrameTime;
  std::chrono::high_resolution_clock::time_point frameStart;
  
public:
  void setTargetFPS(float fps) {
    targetFrameTime = 1.0f / fps;
  }
  
  void beginFrame() {
    frameStart = std::chrono::high_resolution_clock::now();
  }
  
  void endFrame() {
    auto frameEnd = std::chrono::high_resolution_clock::now();
    float frameTime = std::chrono::duration<float>(frameEnd - frameStart).count();
    
    if(frameTime < targetFrameTime) {
      float sleepTime = targetFrameTime - frameTime;
      std::this_thread::sleep_for(std::chrono::duration<float>(sleepTime));
    }
  }
};

MOBILE CONSIDERATIONS

Power Management:
- Reduce frame rate when not actively playing
- Use lower precision when battery is low
- Thermal throttling awareness

Thermal Throttling:
class ThermalManager {
private:
  float thermalState = 0.0f; // 0.0 = cool, 1.0 = hot
  
public:
  void updateThermalState() {
    // Platform-specific thermal monitoring
    // Adjust quality settings based on temperature
  }
  
  float getQualityMultiplier() {
    return std::max(0.3f, 1.0f - thermalState * 0.7f);
  }
};

Battery Optimization:
- Reduce frame rate on battery power
- Lower quality settings for longer play time
- Aggressive culling when power limited

PROFILING AND DEBUGGING

Frame Time Visualization:
class FrameGraph {
private:
  std::vector<float> frameTimes;
  size_t maxSamples = 300; // 5 seconds at 60 FPS
  
public:
  void addSample(float frameTime) {
    frameTimes.push_back(frameTime);
    if(frameTimes.size() > maxSamples) {
      frameTimes.erase(frameTimes.begin());
    }
  }
  
  void render() {
    // Render frame time graph
    ImGui::PlotLines("Frame Time", frameTimes.data(), frameTimes.size(),
                    0, nullptr, 0.0f, 33.33f, ImVec2(0, 80));
  }
};

Stutter Detection:
class StutterDetector {
private:
  float averageFrameTime = 16.67f;
  uint32_t stutterCount = 0;
  
public:
  void processSample(float frameTime) {
    averageFrameTime = averageFrameTime * 0.95f + frameTime * 0.05f;
    
    // Detect significant frame time spikes
    if(frameTime > averageFrameTime * 2.0f) {
      stutterCount++;
      // Log stutter event for analysis
    }
  }
};

PLATFORM-SPECIFIC OPTIMIZATIONS

Windows:
- SetThreadPriority for timing threads
- QueryPerformanceCounter for high precision timing
- DWM integration for composition timing

Android:
- Choreographer for display sync
- SurfaceFlinger integration
- GPU frequency scaling awareness

iOS:
- CADisplayLink for frame synchronization
- Metal Performance Shaders for adaptive quality
- iOS thermal state monitoring

Console:
- Platform-specific VSync methods
- Fixed refresh rates (60Hz/120Hz)
- Guaranteed performance characteristics

COMMON ISSUES

Frame Drops:
- CPU/GPU work exceeds frame budget
- Solution: Adaptive quality, better culling

Micro-Stutter:
- Small but regular frame time variations
- Solution: Better thread scheduling, memory management

Input Lag:
- Too many frames in flight
- Solution: Reduce buffering, optimize pipeline

Tearing:
- Display updates during frame generation
- Solution: Proper VSync, adaptive sync

BEST PRACTICES

Timing Guidelines:
- Measure both CPU and GPU time separately
- Account for driver overhead in timing
- Use moving averages to smooth measurements

Quality Management:
- Implement multiple quality presets
- Allow user override of automatic scaling
- Provide visual feedback for quality changes

Performance Monitoring:
- Log frame time statistics
- Track quality adjustment frequency
- Monitor thermal and power state changes