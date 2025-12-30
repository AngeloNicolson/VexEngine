#pragma once

#include "../backend/vulkan/device.hpp"
#include "../backend/vulkan/swap_chain.hpp"

#include <vector>
#include <vulkan/vulkan.h>

namespace GameEngine::Renderer
{

/**
 * @brief Manages command buffer recording and frame presentation.
 *
 * Handles the complete frame lifecycle: acquiring swapchain images,
 * recording render commands, and submitting for presentation.
 *
 * @section double_buffering Double Buffering
 * Uses multiple command buffers (one per swapchain image) to allow
 * CPU recording while GPU executes previous frame. This prevents
 * stalls where CPU waits for GPU or vice versa.
 *
 * @section frame_lifecycle Frame Lifecycle
 * 1. beginFrame() - Acquires swapchain image, begins command recording
 * 2. beginRenderPass() - Starts render pass, sets viewport/scissor
 * 3. [User records draw commands]
 * 4. endRenderPass() - Ends render pass
 * 5. endFrame() - Ends recording, submits to GPU, presents
 *
 * @section dod_notes DOD Considerations
 * - Command buffers stored contiguously in vector
 * - Frame state tracked with simple flags (no complex state machines)
 * - Indices used rather than pointers for frame tracking
 */
class Renderer
{
  public:
    /**
     * @brief Creates a renderer with command buffers.
     * @param device Reference to VulkanDevice for command pool access.
     * @param swapChain Reference to SwapChain for image acquisition and presentation.
     */
    Renderer(Graphics::VulkanDevice& device, Graphics::SwapChain& swapChain);

    /**
     * @brief Destroys renderer and frees command buffers.
     */
    ~Renderer();

    // No copying - command buffers can't be shared
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    /**
     * @brief Begins a new frame.
     *
     * Acquires the next swapchain image and begins recording commands.
     *
     * @return The command buffer to record into.
     */
    VkCommandBuffer beginFrame();

    /**
     * @brief Ends the current frame.
     *
     * Finishes command recording, submits to GPU queue, and presents.
     */
    void endFrame();

    /**
     * @brief Begins the render pass.
     *
     * Clears the framebuffer and sets dynamic viewport/scissor state.
     */
    void beginRenderPass();

    /**
     * @brief Ends the render pass.
     */
    void endRenderPass();

    /**
     * @brief Gets the current command buffer.
     * @return Active command buffer (valid between beginFrame/endFrame).
     */
    VkCommandBuffer getCurrentCommandBuffer() const { return currentCommandBuffer; }

    /**
     * @brief Gets the current frame index.
     * @return Index into the command buffer array (0 to imageCount-1).
     */
    uint32_t getFrameIndex() const { return currentFrameIndex; }

    /**
     * @brief Checks if currently recording a frame.
     * @return True between beginFrame() and endFrame() calls.
     */
    bool isFrameInProgress() const { return isFrameStarted; }

  private:
    Graphics::VulkanDevice& device; ///< Device reference for command pool
    Graphics::SwapChain& swapChain; ///< SwapChain for images and presentation

    std::vector<VkCommandBuffer> commandBuffers; ///< One per swapchain image

    VkCommandBuffer currentCommandBuffer = VK_NULL_HANDLE; ///< Active recording buffer
    uint32_t currentImageIndex = 0;                        ///< Acquired swapchain image
    uint32_t currentFrameIndex = 0;                        ///< Current frame slot

    bool isFrameStarted = false; ///< Safety flag for frame state
};

} // namespace GameEngine::Renderer
