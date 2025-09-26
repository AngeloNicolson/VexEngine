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

#include "../../core/game_object.hpp"
#include "../../core/camera.hpp"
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

      void renderGameObjects(VkCommandBuffer commandBuffer, std::vector<Core::GameObject>& gameObjects, const Core::Camera& camera);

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
