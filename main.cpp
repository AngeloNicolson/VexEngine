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

        std::cout << "Framebuffer created and filled with gradient!\n";

        float pixelX = 400.0f;
        float pixelY = 300.0f;
        float pixelVelocityX = 1.8f;
        float pixelVelocityY = 2.8f;
        float gravity = 0.5f;

        // Main loop
        while (!window.shouldClose())
        {
            window.pollEvents();
            // Clear pixels
            framebuffer.clear(vec3(0.0f, 0.0f, 0.0f));

            // Update Position
            pixelVelocityY += gravity;

            // Update Position
            pixelX += pixelVelocityX;
            pixelY += pixelVelocityY;

            // Bounce at left/right edges
            if (pixelX < 0 || pixelX >= 800)
            {
                pixelVelocityX = -pixelVelocityX * 0.8f; // Bounce with energy loss
                pixelX = (pixelX < 0) ? 0 : 799; // Clamp to edge
            }

            // Bounce at top edge
            if (pixelY < 0)
            {
                pixelY = 0;
                pixelVelocityY = -pixelVelocityY * 0.8f;
            }

            // Bounce at bottom edge
            if (pixelY >= 600) // Hit bottom
            {
                pixelY = 599; // Clamp to ground

                // Bounce with energy loss
                pixelVelocityY = -pixelVelocityY * 0.8f;

                // Apply friction to horizontal motion when hitting ground
                pixelVelocityX *= 0.85f;

                // Stop if velocities are too weak
                if (pixelVelocityY > -1.0f && pixelVelocityY < 1.0f)
                {
                    pixelVelocityY = 0;
                }

                if (pixelVelocityX > -0.5f && pixelVelocityX < 0.5f)
                {
                    pixelVelocityX = 0;
                }
            }
            int x = (int)pixelX;
            int y = (int)pixelY;

            if (x >= 0 && x < 800 && y >= 0 && y < 600)
            {
                framebuffer.setPixel(x, y, vec3(1.0f, 1.0f, 1.0f));
            }

            // Need to update position of pixel

            // Need to clear pixel
            // framebuffer.clear(vec3(0.0f, 0.0f, 0.0f));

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
