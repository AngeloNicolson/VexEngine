#include "engine/platform/window.hpp"
#include "engine/platform/input.hpp"
#include "engine/backend/vulkan/device.hpp"
#include "engine/backend/vulkan/swap_chain.hpp"
#include "engine/backend/vulkan/pipeline.hpp"
#include "engine/renderer/renderer.hpp"
#include "engine/renderer/mesh.hpp"
#include "engine/renderer/camera.hpp"
#include "engine/ecs/transform_system.hpp"
#include "engine/gui/imgui_layer.hpp"
#include "engine/gui/pipeline_inspector.hpp"
#include "engine/renderer/frame_stats.hpp"

#include <imgui.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

int main()
{
    std::cerr << "[DEBUG] Starting Kondor Engine..." << std::endl;
    try
    {
        // Create window
        std::cerr << "[DEBUG] Creating window..." << std::endl;
        GameEngine::Platform::VulkanWindow window{800, 600, "Kondor Engine"};

        // Initialize Vulkan device
        std::cerr << "[DEBUG] Creating Vulkan device..." << std::endl;
        GameEngine::Graphics::VulkanDevice device{window};

        // Let the compositor assign the real window size before we size the
        // swapchain to it. On Wayland the size arrives via a configure event,
        // so pump events until we have a non-zero framebuffer.
        while (window.getExtent().width == 0 || window.getExtent().height == 0)
        {
            window.pollEvents();
        }

        // Create swap chain
        std::cerr << "[DEBUG] Creating swap chain..." << std::endl;
        GameEngine::Graphics::SwapChain swapChain{device, window.getExtent()};

        // Create graphics pipeline
        std::cerr << "[DEBUG] Creating pipeline..." << std::endl;
        GameEngine::Graphics::Pipeline pipeline{device, swapChain.getRenderPass(), "build/shaders"};

        // Create renderer
        std::cerr << "[DEBUG] Creating renderer..." << std::endl;
        GameEngine::Renderer::Renderer renderer{device, swapChain};

        // ===== IMGUI =====
        std::cerr << "[DEBUG] Creating ImGui layer..." << std::endl;
        GameEngine::GUI::ImGuiLayer imgui{window, device, swapChain};

        // ===== GPU PIPELINE INSPECTOR (visual debug overlay) =====
        GameEngine::GUI::PipelineInspector inspector;
        GameEngine::Renderer::FrameStats frameStats;

        // ===== INPUT SYSTEM =====
        std::cerr << "[DEBUG] Creating input system..." << std::endl;
        GameEngine::Platform::Input input{window.getNativeHandle()};

        // ===== TRANSFORM SYSTEM (DOD) =====
        GameEngine::ECS::TransformSystem transforms;

        // ===== CAMERA =====
        float aspectRatio = static_cast<float>(window.getExtent().width)
                          / static_cast<float>(window.getExtent().height);
        GameEngine::Renderer::Camera camera{transforms, aspectRatio};
        camera.setPosition(glm::vec3(0.0f, 0.0f, 3.0f)); // Directly in front of triangle

        // ===== ONE STATIC TRIANGLE =====
        auto triangle = transforms.createNamed("triangle");
        transforms.setPosition(triangle, glm::vec3(0.0f, 0.0f, 0.0f));
        transforms.setScale(triangle, 1.0f);

        // ===== MESH =====
        std::vector<std::unique_ptr<GameEngine::Renderer::Mesh>> meshes;
        meshes.push_back(std::make_unique<GameEngine::Renderer::Mesh>(device));
        transforms.setMesh(triangle, 0);

        // Define RGB triangle vertices (SoA - Structure of Arrays)
        std::vector<glm::vec3> positions = {
            { 0.0f,  0.5f, 0.0f},  // Top
            { 0.5f, -0.5f, 0.0f},  // Bottom-right
            {-0.5f, -0.5f, 0.0f}   // Bottom-left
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
        meshes[0]->setPositions(positions);
        meshes[0]->setColors(colors);
        meshes[0]->setUVs(uvs);
        meshes[0]->uploadToGPU();

        std::cerr << "[DEBUG] Kondor Engine initialized successfully!" << std::endl;
        std::cerr << "[DEBUG] Transform system active with " << transforms.count() << " entities." << std::endl;
        std::cerr << "[DEBUG] - Camera: " << camera.getTransformID() << std::endl;
        std::cerr << "[DEBUG] - Triangle: " << triangle << " (at origin)" << std::endl;
        std::cerr << "[DEBUG] Controls: WASD=move, Mouse=look, Space/Ctrl=up/down, Shift=sprint, Esc=toggle mouse" << std::endl;
        std::cerr << "[DEBUG] Entering render loop..." << std::endl;

        // Capture mouse for FPS controls
        input.captureMouse();

        // Delta time tracking
        auto lastTime = std::chrono::high_resolution_clock::now();

        // Main render loop
        while (!window.shouldClose())
        {
            // Calculate delta time
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;

            // ===== INPUT =====
            window.pollEvents();
            input.update();

            // ===== UPDATE CAMERA =====
            camera.update(input, deltaTime);

            // Recompute world matrices for dirty transforms
            transforms.updateDirty();

            // ===== FRAME STATS (smoothed FPS for the overlay) =====
            frameStats.deltaTime = deltaTime;
            float instFps = deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;
            frameStats.fps = (frameStats.fps <= 0.0f)
                                 ? instFps
                                 : frameStats.fps * 0.9f + instFps * 0.1f;

            // ===== IMGUI NEW FRAME =====
            imgui.newFrame();

            // GPU pipeline visualization (reads last frame's counters).
            // The first mesh (the triangle) drives the step-through walkthrough.
            inspector.draw(pipeline.getInfo(), swapChain, frameStats,
                           meshes.empty() ? nullptr : meshes[0].get());

            // ===== RENDER =====
            if (auto commandBuffer = renderer.beginFrame())
            {
                renderer.beginRenderPass();
                pipeline.bind(commandBuffer);

                // Get camera matrices
                glm::mat4 viewProj = camera.getViewProjectionMatrix();

                // Per-frame counters for the inspector overlay.
                uint32_t draws = 0;
                uint32_t verts = 0;
                glm::mat4 lastMVP{1.0f};

                // Iterate all transforms and render those with meshes
                for (size_t i = 0; i < transforms.count(); ++i)
                {
                    auto meshID = transforms.getMesh(static_cast<GameEngine::ECS::TransformID>(i));
                    if (meshID == GameEngine::ECS::INVALID_MESH) continue;

                    // Compute MVP: ViewProjection * Model
                    const glm::mat4& model = transforms.getWorldMatrix(
                        static_cast<GameEngine::ECS::TransformID>(i));
                    glm::mat4 mvp = viewProj * model;

                    // Push MVP and draw
                    pipeline.pushMVP(commandBuffer, mvp);
                    meshes[meshID]->bind(commandBuffer);
                    meshes[meshID]->draw(commandBuffer);

                    ++draws;
                    verts += static_cast<uint32_t>(meshes[meshID]->vertexCount());
                    lastMVP = mvp;
                }

                // Render ImGui
                imgui.render(commandBuffer);

                renderer.endRenderPass();

                // Publish this frame's counters for next frame's overlay.
                frameStats.drawCalls = draws;
                frameStats.verticesSubmitted = verts;
                frameStats.lastMVP = lastMVP;
                frameStats.imageIndex = renderer.getImageIndex();
                frameStats.frameIndex = renderer.getFrameIndex();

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
