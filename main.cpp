#include "engine/platform/window.hpp"
#include "engine/rendering/vulkan/device.hpp"
#include "engine/rendering/vulkan/swap_chain.hpp"

#include <iostream>
#include <stdexcept>

int main()
{
  try
  {
    // Create window
    GameEngine::Platform::VulkanWindow window{800, 600, "WildCore - Ray Tracing"};

    // Initialize Vulkan device
    GameEngine::Graphics::VulkanDevice device{window};

    // Create swap chain
    GameEngine::Graphics::SwapChain swapChain{device, window.getExtent()};

    std::cout << "Vulkan initialized successfully!\n";
    std::cout << "Window: 800x600\n";
    std::cout << "Ready for ray tracing implementation.\n";

    // Main loop
    while (!window.shouldClose())
    {
      window.pollEvents();

      // TODO: Ray tracing will go here
      // 1. Render to CPU framebuffer
      // 2. Copy framebuffer to Vulkan image
      // 3. Present
    }

    return 0;
  }
  catch (const std::exception& e)
  {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }
}
