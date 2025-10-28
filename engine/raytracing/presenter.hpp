#pragma once

#include "framebuffer.hpp"
#include "../rendering/vulkan/device.hpp"
#include "../rendering/vulkan/swap_chain.hpp"
#include <vulkan/vulkan.h>

namespace WildCore
{
  namespace Raytracing
  {
    /**
     * @brief Presents CPU-rendered framebuffers to the screen via Vulkan
     */
    class Presenter
    {
    public:
      Presenter(GameEngine::Graphics::VulkanDevice& device,
                GameEngine::Graphics::SwapChain& swapChain);
      ~Presenter();

      // Delete copy constructors
      Presenter(const Presenter&) = delete;
      Presenter& operator=(const Presenter&) = delete;

      /**
       * @brief Copy framebuffer to Vulkan and present to screen
       */
      void present(const FrameBuffer& framebuffer);

    private:
      GameEngine::Graphics::VulkanDevice& device;
      GameEngine::Graphics::SwapChain& swapChain;

      VkBuffer stagingBuffer;
      VkDeviceMemory stagingBufferMemory;
      size_t stagingBufferSize;

      void createStagingBuffer(size_t size);
      void cleanupStagingBuffer();
      void transitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout);
    };

  } // namespace Raytracing
} // namespace WildCore
