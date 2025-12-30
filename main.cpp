#include "engine/platform/window.hpp"
#include "engine/backend/vulkan/device.hpp"
#include "engine/backend/vulkan/swap_chain.hpp"
#include "engine/backend/vulkan/pipeline.hpp"
#include "engine/renderer/renderer.hpp"
#include "engine/renderer/mesh.hpp"

#include <glm/glm.hpp>
#include <iostream>
#include <stdexcept>
#include <vector>

int main()
{
    try
    {
        // Create window
        GameEngine::Platform::VulkanWindow window{800, 600, "WildCore Engine"};

        // Initialize Vulkan device
        GameEngine::Graphics::VulkanDevice device{window};

        // Create swap chain
        GameEngine::Graphics::SwapChain swapChain{device, window.getExtent()};

        // Create graphics pipeline
        GameEngine::Graphics::Pipeline pipeline{device, swapChain.getRenderPass(), "build/shaders"};

        // Create renderer
        GameEngine::Renderer::Renderer renderer{device, swapChain};

        // Create mesh with SoA data
        GameEngine::Renderer::Mesh triangleMesh{device};

        // Define RGB triangle vertices (SoA - Structure of Arrays)
        std::vector<glm::vec3> positions = {
            { 0.0f, -0.5f, 0.0f},  // Top
            { 0.5f,  0.5f, 0.0f},  // Bottom-right
            {-0.5f,  0.5f, 0.0f}   // Bottom-left
        };

        std::vector<glm::vec3> colors = {
            {1.0f, 0.0f, 0.0f},  // Red
            {0.0f, 1.0f, 0.0f},  // Green
            {0.0f, 0.0f, 1.0f}   // Blue
        };

        std::vector<glm::vec2> uvs = {
            {0.5f, 0.0f},  // Top
            {1.0f, 1.0f},  // Bottom-right
            {0.0f, 1.0f}   // Bottom-left
        };

        // Set mesh data and upload to GPU
        triangleMesh.setPositions(positions);
        triangleMesh.setColors(colors);
        triangleMesh.setUVs(uvs);
        triangleMesh.uploadToGPU();

        std::cout << "WildCore Engine initialized successfully!\n";

        // Main render loop
        while (!window.shouldClose())
        {
            window.pollEvents();

            // Begin frame and get command buffer
            if (auto commandBuffer = renderer.beginFrame())
            {
                renderer.beginRenderPass();

                // Bind pipeline and draw mesh
                pipeline.bind(commandBuffer);
                triangleMesh.bind(commandBuffer);
                triangleMesh.draw(commandBuffer);

                renderer.endRenderPass();
                renderer.endFrame();
            }
        }

        // Wait for GPU to finish before cleanup
        vkDeviceWaitIdle(device.device());

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
