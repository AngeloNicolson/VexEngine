#include "engine/platform/window.hpp"
#include "engine/backend/vulkan/device.hpp"
#include "engine/backend/vulkan/swap_chain.hpp"

#include <iostream>
#include <stdexcept>

#include "engine/backend/vulkan/pipeline.hpp"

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
        
         GameEngine::Graphics::Pipeline pipeline{device, swapChain.getRenderPass(), "build/shaders"};

        std::cout << "Vulkan initialized successfully!\n";

        // Main loop
        while (!window.shouldClose())
        {
            window.pollEvents();
        }

        return 0;
    }

    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
