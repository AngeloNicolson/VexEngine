#include "presenter.hpp"
#include <cstring>
#include <stdexcept>

namespace WildCore
{
  namespace Raytracing
  {
    Presenter::Presenter(GameEngine::Graphics::VulkanDevice& device,
                         GameEngine::Graphics::SwapChain& swapChain)
        : device(device), swapChain(swapChain), stagingBuffer(VK_NULL_HANDLE),
          stagingBufferMemory(VK_NULL_HANDLE), stagingBufferSize(0)
    {
      // Staging buffer will be created on first present() call
    }

    Presenter::~Presenter()
    {
      cleanupStagingBuffer();
    }

    void Presenter::createStagingBuffer(size_t size)
    {
      if (stagingBuffer != VK_NULL_HANDLE && stagingBufferSize >= size)
      {
        return; // Buffer already exists and is large enough
      }

      // Clean up old buffer if it exists
      cleanupStagingBuffer();

      stagingBufferSize = size;

      // Create staging buffer (CPU-accessible)
      device.createBuffer(
          size,
          VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
          stagingBuffer,
          stagingBufferMemory);
    }

    void Presenter::cleanupStagingBuffer()
    {
      if (stagingBuffer != VK_NULL_HANDLE)
      {
        vkDestroyBuffer(device.device(), stagingBuffer, nullptr);
        stagingBuffer = VK_NULL_HANDLE;
      }

      if (stagingBufferMemory != VK_NULL_HANDLE)
      {
        vkFreeMemory(device.device(), stagingBufferMemory, nullptr);
        stagingBufferMemory = VK_NULL_HANDLE;
      }

      stagingBufferSize = 0;
    }

    void Presenter::transitionImageLayout(VkImage image, VkImageLayout oldLayout,
                                           VkImageLayout newLayout)
    {
      VkCommandBuffer commandBuffer = device.beginSingleTimeCommands();

      VkImageMemoryBarrier barrier{};
      barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
      barrier.oldLayout = oldLayout;
      barrier.newLayout = newLayout;
      barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.image = image;
      barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      barrier.subresourceRange.baseMipLevel = 0;
      barrier.subresourceRange.levelCount = 1;
      barrier.subresourceRange.baseArrayLayer = 0;
      barrier.subresourceRange.layerCount = 1;

      VkPipelineStageFlags sourceStage;
      VkPipelineStageFlags destinationStage;

      if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
      {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
      }
      else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
               newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
      {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = 0;
        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
      }
      else
      {
        throw std::runtime_error("Unsupported layout transition");
      }

      vkCmdPipelineBarrier(commandBuffer, sourceStage, destinationStage, 0, 0, nullptr, 0, nullptr, 1,
                           &barrier);

      device.endSingleTimeCommands(commandBuffer);
    }

    void Presenter::present(const FrameBuffer& framebuffer)
    {
      // Get pixel data as RGBA bytes
      std::vector<uint8_t> pixelData = framebuffer.getPixelData();
      size_t dataSize = pixelData.size();

      // Create or resize staging buffer if needed
      createStagingBuffer(dataSize);

      // Copy pixel data to staging buffer
      void* data;
      vkMapMemory(device.device(), stagingBufferMemory, 0, dataSize, 0, &data);
      memcpy(data, pixelData.data(), dataSize);
      vkUnmapMemory(device.device(), stagingBufferMemory);

      // Acquire next swapchain image
      uint32_t imageIndex;
      swapChain.waitForFences();
      VkResult result = swapChain.acquireNextImage(&imageIndex);

      if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
      {
        throw std::runtime_error("Failed to acquire swapchain image");
      }

      // Get the swapchain image
      VkImage swapchainImage = swapChain.getImage(imageIndex);

      // Create command buffer for copy operation
      VkCommandBuffer commandBuffer = device.beginSingleTimeCommands();

      // Transition swapchain image to transfer destination
      VkImageMemoryBarrier barrier{};
      barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
      barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
      barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
      barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.image = swapchainImage;
      barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      barrier.subresourceRange.baseMipLevel = 0;
      barrier.subresourceRange.levelCount = 1;
      barrier.subresourceRange.baseArrayLayer = 0;
      barrier.subresourceRange.layerCount = 1;
      barrier.srcAccessMask = 0;
      barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

      vkCmdPipelineBarrier(
          commandBuffer,
          VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
          VK_PIPELINE_STAGE_TRANSFER_BIT,
          0,
          0, nullptr,
          0, nullptr,
          1, &barrier);

      // Copy buffer to image
      VkBufferImageCopy region{};
      region.bufferOffset = 0;
      region.bufferRowLength = 0;
      region.bufferImageHeight = 0;
      region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      region.imageSubresource.mipLevel = 0;
      region.imageSubresource.baseArrayLayer = 0;
      region.imageSubresource.layerCount = 1;
      region.imageOffset = {0, 0, 0};
      region.imageExtent = {
          swapChain.getSwapChainExtent().width,
          swapChain.getSwapChainExtent().height,
          1};

      vkCmdCopyBufferToImage(
          commandBuffer,
          stagingBuffer,
          swapchainImage,
          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
          1,
          &region);

      // Transition to present layout
      barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
      barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
      barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
      barrier.dstAccessMask = 0;

      vkCmdPipelineBarrier(
          commandBuffer,
          VK_PIPELINE_STAGE_TRANSFER_BIT,
          VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
          0,
          0, nullptr,
          0, nullptr,
          1, &barrier);

      device.endSingleTimeCommands(commandBuffer);

      // Present the image
      swapChain.submitCommandBuffers(&commandBuffer, &imageIndex);
    }

  } // namespace Raytracing
} // namespace WildCore
