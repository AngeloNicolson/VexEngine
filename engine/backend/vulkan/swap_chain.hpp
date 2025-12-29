#pragma once

#include "device.hpp"

// Vulkan headers
#include <vulkan/vulkan.h>

// std lib headers
#include <memory>
#include <vector>

namespace GameEngine
{
namespace Graphics
{

/**
 * @brief Manages the Vulkan swap chain for presenting rendered images to the screen.
 *
 * The swap chain handles double/triple buffering, synchronization between
 * CPU and GPU, and manages framebuffers for rendering.
 */
class SwapChain
{
  public:
    /// Maximum number of frames that can be processed concurrently
    static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

    /**
     * @brief Creates a new swap chain.
     * @param deviceRef Reference to the Vulkan device.
     * @param windowExtent The dimensions of the window.
     */
    SwapChain(VulkanDevice& deviceRef, VkExtent2D windowExtent);

    /**
     * @brief Creates a new swap chain, reusing resources from an old one.
     * @param deviceRef Reference to the Vulkan device.
     * @param windowExtent The dimensions of the window.
     * @param previous The previous swap chain to take resources from.
     */
    SwapChain(VulkanDevice& deviceRef, VkExtent2D windowExtent, std::shared_ptr<SwapChain> previous);

    ~SwapChain();

    // No copying
    SwapChain(const SwapChain&) = delete;
    SwapChain& operator=(const SwapChain&) = delete;

    /**
     * @brief Gets the framebuffer at the specified index.
     * @param index The index of the framebuffer.
     * @return The VkFramebuffer handle.
     */
    VkFramebuffer getFrameBuffer(int index) { return swapChainFramebuffers[index]; }

    /**
     * @brief Gets the render pass used by this swap chain.
     * @return The VkRenderPass handle.
     */
    VkRenderPass getRenderPass() { return renderPass; }

    /**
     * @brief Gets the image view at the specified index.
     * @param index The index of the image view.
     * @return The VkImageView handle.
     */
    VkImageView getImageView(int index) { return swapChainImageViews[index]; }

    /**
     * @brief Gets the swap chain image at the specified index.
     * @param index The index of the image.
     * @return The VkImage handle.
     */
    VkImage getImage(int index) { return swapChainImages[index]; }

    /**
     * @brief Gets the number of images in the swap chain.
     * @return The number of swap chain images.
     */
    size_t imageCount() { return swapChainImages.size(); }

    /**
     * @brief Gets the image format of the swap chain.
     * @return The VkFormat of swap chain images.
     */
    VkFormat getSwapChainImageFormat() { return swapChainImageFormat; }

    /**
     * @brief Gets the extent (dimensions) of the swap chain.
     * @return The VkExtent2D of the swap chain.
     */
    VkExtent2D getSwapChainExtent() { return swapChainExtent; }

    /// @brief Gets the width of the swap chain in pixels.
    uint32_t width() { return swapChainExtent.width; }

    /// @brief Gets the height of the swap chain in pixels.
    uint32_t height() { return swapChainExtent.height; }

    /**
     * @brief Calculates the aspect ratio of the swap chain.
     * @return The width divided by height as a float.
     */
    float extentAspectRatio()
    {
        return static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height);
    }

    /**
     * @brief Finds a suitable depth buffer format.
     * @return The VkFormat suitable for depth buffering.
     */
    VkFormat findDepthFormat();

    /**
     * @brief Acquires the next available image from the swap chain.
     * @param imageIndex Pointer to store the acquired image index.
     * @return VkResult indicating success or failure.
     */
    VkResult acquireNextImage(uint32_t* imageIndex);

    /**
     * @brief Submits command buffers for execution and presents the result.
     * @param buffers The command buffers to submit.
     * @param imageIndex Pointer to the image index being presented.
     * @return VkResult indicating success or failure.
     */
    VkResult submitCommandBuffers(const VkCommandBuffer* buffers, uint32_t* imageIndex);

    /**
     * @brief Waits for all in-flight fences to complete.
     */
    void waitForFences();

    /**
     * @brief Compares swap chain formats for compatibility.
     * @param swapChain The swap chain to compare with.
     * @return True if formats match, false otherwise.
     */
    bool compareSwapFormats(const SwapChain& swapChain) const
    {
        return swapChain.swapChainDepthFormat == swapChainDepthFormat &&
               swapChain.swapChainImageFormat == swapChainImageFormat;
    }

  private:
    void init();
    void createSwapChain();
    void createImageViews();
    void createDepthResources();
    void createRenderPass();
    void createFramebuffers();
    void createSyncObjects();

    /**
     * @brief Chooses the best surface format from available options.
     * @param availableFormats List of available surface formats.
     * @return The chosen VkSurfaceFormatKHR.
     */
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);

    /**
     * @brief Chooses the best present mode for the swap chain.
     *
     * Available modes: FIFO, Mailbox, Immediate.
     * - FIFO: V-sync, guaranteed available
     * - Mailbox: Triple buffering, low latency
     * - Immediate: No sync, may tear
     *
     * @param availablePresentModes List of available present modes.
     * @return The chosen VkPresentModeKHR.
     */
    VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);

    /**
     * @brief Chooses the swap extent (resolution) for the swap chain.
     * @param capabilities The surface capabilities.
     * @return The chosen VkExtent2D.
     */
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

    VkFormat swapChainImageFormat;           ///< Format of swap chain images
    VkFormat swapChainDepthFormat;           ///< Format of depth buffer
    VkExtent2D swapChainExtent;              ///< Dimensions of swap chain

    std::vector<VkFramebuffer> swapChainFramebuffers;  ///< Framebuffers for rendering
    VkRenderPass renderPass;                           ///< Render pass for this swap chain

    std::vector<VkImage> depthImages;              ///< Depth buffer images
    std::vector<VkDeviceMemory> depthImageMemories; ///< Memory for depth images
    std::vector<VkImageView> depthImageViews;      ///< Views into depth images
    std::vector<VkImage> swapChainImages;          ///< Swap chain images
    std::vector<VkImageView> swapChainImageViews;  ///< Views into swap chain images

    Graphics::VulkanDevice& device;  ///< Reference to the Vulkan device
    VkExtent2D windowExtent;         ///< Window dimensions

    VkSwapchainKHR swapChain;                   ///< Handle to the swap chain
    std::shared_ptr<SwapChain> oldSwapChain;   ///< Previous swap chain for recreation

    /// Semaphores to signal when an image is available for rendering
    std::vector<VkSemaphore> imageAvailableSemaphores;
    /// Semaphores to signal when rendering is finished and presentation can happen
    std::vector<VkSemaphore> renderFinishedSemaphores;
    /// Fences for CPU-GPU synchronization
    std::vector<VkFence> inFlightFences;
    /// Tracks which images are currently being rendered to
    std::vector<VkFence> imagesInFlight;

    size_t currentFrameIndex = 0;  ///< Current frame for synchronization

    std::vector<size_t> frameToSemaphoreIndex;   ///< Maps frames to semaphore indices
    std::vector<uint32_t> frameToImageIndex;     ///< Maps frames to image indices
};

} // namespace Graphics
} // namespace GameEngine
