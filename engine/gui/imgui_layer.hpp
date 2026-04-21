#pragma once

#include "../backend/vulkan/device.hpp"
#include "../backend/vulkan/swap_chain.hpp"
#include "../platform/window.hpp"

#include <vulkan/vulkan.h>

namespace GameEngine::GUI
{

/**
 * @brief Manages Dear ImGui integration with Vulkan/GLFW.
 *
 * Handles initialization, rendering, and cleanup of ImGui.
 * Call newFrame() at the start of each frame, then render your
 * UI using ImGui calls, then call render() before ending the render pass.
 */
class ImGuiLayer
{
  public:
    /**
     * @brief Initializes ImGui with Vulkan and GLFW backends.
     * @param window Reference to the GLFW window.
     * @param device Reference to the Vulkan device.
     * @param swapChain Reference to the swap chain.
     */
    ImGuiLayer(Platform::VulkanWindow& window,
               Graphics::VulkanDevice& device,
               Graphics::SwapChain& swapChain);

    /**
     * @brief Cleans up ImGui resources.
     */
    ~ImGuiLayer();

    // No copying
    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    /**
     * @brief Starts a new ImGui frame.
     *
     * Call this at the beginning of your frame, before any ImGui calls.
     */
    void newFrame();

    /**
     * @brief Renders ImGui draw data to the command buffer.
     *
     * Call this after all your ImGui calls, before ending the render pass.
     * @param commandBuffer The active command buffer to record into.
     */
    void render(VkCommandBuffer commandBuffer);

  private:
    void createDescriptorPool();
    void initImGui();
    void setupStyle();

    Graphics::VulkanDevice& device;
    Graphics::SwapChain& swapChain;
    Platform::VulkanWindow& window;

    VkDescriptorPool imguiPool = VK_NULL_HANDLE;
};

} // namespace GameEngine::GUI
