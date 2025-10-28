#pragma once

#include "device.hpp"

// Vulkan headers
#include <vulkan/vulkan.h>

// std lib headers
#include <vector>
#include <memory>

namespace GameEngine
{
  namespace Graphics
  {

    class SwapChain
    {
    public:
      static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

      SwapChain(VulkanDevice& deviceRef, VkExtent2D windowExtent);
      // Constructor to take in the previous swap chain
      SwapChain(VulkanDevice& deviceRef, VkExtent2D windowExtent, std::shared_ptr<SwapChain> previous);
      ~SwapChain();

      SwapChain(const SwapChain&) = delete;
      SwapChain& operator=(const SwapChain&) = delete;

      VkFramebuffer getFrameBuffer(int index) { return swapChainFramebuffers[index]; }
      VkRenderPass getRenderPass() { return renderPass; }
      VkImageView getImageView(int index) { return swapChainImageViews[index]; }
      VkImage getImage(int index) { return swapChainImages[index]; }
      size_t imageCount() { return swapChainImages.size(); }
      VkFormat getSwapChainImageFormat() { return swapChainImageFormat; }
      VkExtent2D getSwapChainExtent() { return swapChainExtent; }
      uint32_t width() { return swapChainExtent.width; }
      uint32_t height() { return swapChainExtent.height; }

      float extentAspectRatio()
      {
        return static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height);
      }
      VkFormat findDepthFormat();

      VkResult acquireNextImage(uint32_t* imageIndex);
      VkResult submitCommandBuffers(const VkCommandBuffer* buffers, uint32_t* imageIndex);
      void waitForFences();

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

      // Helper functions
      VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
      /**
       * @breif This is the present mode for frames
       *
       * Other Modes FIFO, Mailbox, Immediate. See notes.txt for pros and cons of each mode
       **/
      VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
      VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

      VkFormat swapChainImageFormat;
      VkFormat swapChainDepthFormat;
      VkExtent2D swapChainExtent;

      std::vector<VkFramebuffer> swapChainFramebuffers;
      VkRenderPass renderPass;

      std::vector<VkImage> depthImages;
      std::vector<VkDeviceMemory> depthImageMemories;
      std::vector<VkImageView> depthImageViews;
      std::vector<VkImage> swapChainImages;
      std::vector<VkImageView> swapChainImageViews;

      Graphics::VulkanDevice& device;
      VkExtent2D windowExtent;

      VkSwapchainKHR swapChain;
      std::shared_ptr<SwapChain> oldSwapChain;

      /**
       * @breif These handle the state of the images has been aquired and os redy for rendering. Onother one to signal
       *that rendering has finnished adn presentation can happen
       *
       **/
      std::vector<VkSemaphore> imageAvailableSemaphores;
      std::vector<VkSemaphore> renderFinishedSemaphores;
      std::vector<VkFence> inFlightFences;
      std::vector<VkFence> imagesInFlight;
      
      // Frame tracking for proper synchronization
      size_t currentFrameIndex = 0;  // For CPU-GPU sync (fences), 0 to MAX_FRAMES_IN_FLIGHT-1
      
      // Track which semaphore and image each frame is using
      std::vector<size_t> frameToSemaphoreIndex;  // Which semaphore each frame used
      std::vector<uint32_t> frameToImageIndex;    // Which image each frame is rendering to
    };
  } // namespace Graphics
} // namespace GameEngine
