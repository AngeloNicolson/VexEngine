#include "engine/platform/window.hpp"
#include "engine/raytracing/framebuffer.hpp"
#include "engine/raytracing/presenter.hpp"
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

        // Create CPU framebuffer
        FrameBuffer framebuffer(800, 600);

        // Create presenter to display framebuffer via Vulkan
        WildCore::Raytracing::Presenter presenter(device, swapChain);

        // Fill framebuffer with gradient (one time for now)
        for (int i = 0; i < 200; i++)
        {
            framebuffer.setPixel(0, i, vec3(1.0f, 1.0f, 1.0f));

        }

        std::cout << "Framebuffer created and filled with gradient!\n";

        // Main loop
        while (!window.shouldClose())
        {
            window.pollEvents();

            // Present the framebuffer to screen
            presenter.present(framebuffer);
        }

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
