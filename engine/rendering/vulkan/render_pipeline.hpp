/**
 * @file vulkan_pipeline.hpp
 * @brief Low-level Vulkan rendering pipeline management
 * 
 * This class provides the core Vulkan rendering functionality including
 * pipeline creation, shader binding, and push constant management.
 * It operates at the GPU API level and has no knowledge of game entities
 * or scene management - it simply executes draw commands.
 */

#pragma once

#include "core/game_object.hpp"
#include "rendering/view.hpp"
#include "pipeline.hpp"
#include "device.hpp"

// std
#include <memory>
#include <vector>

namespace GameEngine
{
  namespace Renderer
  {
    class VulkanPipeline
    {
    public:
      VulkanPipeline(Graphics::VulkanDevice& device, VkRenderPass renderPass);
      ~VulkanPipeline();

      // Delete copy constructors
      VulkanPipeline(const VulkanPipeline&) = delete;
      VulkanPipeline& operator=(const VulkanPipeline&) = delete;

      // Dynamic instance buffer management
      VkBuffer instanceBuffer = VK_NULL_HANDLE;
      VkDeviceMemory instanceBufferMemory = VK_NULL_HANDLE;
      size_t instanceBufferSize = 0;
      void* mappedInstanceMemory = nullptr;
      size_t currentInstanceCapacity = 0;

      void renderGameObjects(VkCommandBuffer commandBuffer, std::vector<Core::GameObject>& gameObjects, const WildCore_Engine::Rendering::View& view);
      void renderVisibleGameObjects(VkCommandBuffer commandBuffer, 
                                   std::vector<Core::GameObject>& allObjects,
                                   const std::vector<size_t>& visibleIndices,
                                   const WildCore_Engine::Rendering::View& view);
      void ensureInstanceBufferCapacity(size_t requiredInstances);
      void updateInstanceBuffer(std::vector<Core::GameObject>& gameObjects);
      void cleanupInstanceBuffer();


    private:
      void createPipelineLayout();
      void createPipeline(VkRenderPass renderPass);

      Graphics::VulkanDevice& vulkanDevice;

      // Reason for using smart pointer is so we dont have to call new and delete
      // for every pipeline
      // (https://www.learncpp.com/cpp-tutorial/introduction-to-smart-pointers-move-semantics/)
      std::unique_ptr<Graphics::GraphicsPipeline> pipeline;

      VkPipelineLayout pipelineLayout;
    };

  } // namespace Renderer

} // namespace GameEngine
