/**
 * @file vulkan_pipeline.cpp
 * @brief Low-level Vulkan rendering pipeline implementation
 * 
 * Implements the core Vulkan rendering functionality including pipeline
 * creation, shader binding, and draw command execution. This is a pure
 * rendering layer with no game logic or entity management.
 */

#include "render_pipeline.hpp"

// libs
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

// std
#include <stdexcept>

namespace GameEngine
{
  namespace Renderer
  {
    // This needs to align with the shader push constant layout
    struct SimplePushConstantData
    {
      glm::mat4 modelMatrix{1.0f};
      glm::mat4 viewMatrix{1.0f};
      glm::mat4 projectionMatrix{1.0f};
    };

    VulkanPipeline::VulkanPipeline(Graphics::VulkanDevice& device, VkRenderPass renderPass) : vulkanDevice{device}
    {
      createPipelineLayout();
      createPipeline(renderPass);
    }

    VulkanPipeline::~VulkanPipeline() { vkDestroyPipelineLayout(vulkanDevice.device(), pipelineLayout, nullptr); }

    // Pipeline Layout
    void VulkanPipeline::createPipelineLayout()
    {
      VkPushConstantRange pushConstantRange{};
      pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
      pushConstantRange.offset = 0;
      pushConstantRange.size = sizeof(SimplePushConstantData);

      VkPipelineLayoutCreateInfo pipelineLayoutInfo{}; // struct

      // Struct member variables
      pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
      pipelineLayoutInfo.setLayoutCount = 0;
      pipelineLayoutInfo.pSetLayouts = nullptr;
      pipelineLayoutInfo.pushConstantRangeCount = 1;
      pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

      if(vkCreatePipelineLayout(vulkanDevice.device(), &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
        {
          throw std::runtime_error("failed to create pipeline layout!");
        };
    }

    // Pipeline
    void VulkanPipeline::createPipeline(VkRenderPass renderPass)
    {
      assert(pipelineLayout != nullptr && "Cannot create pipeline before pipeline layout");

      Graphics::PipelineConfigInfo pipelineConfig{};
      Graphics::GraphicsPipeline::defaultPipelineConfigInfo(pipelineConfig);
      pipelineConfig.renderPass = renderPass;
      pipelineConfig.pipelineLayout = pipelineLayout;
      pipeline = std::make_unique<Graphics::GraphicsPipeline>(vulkanDevice, "Shaders/simple_shader.vert.spv",
                                                              "Shaders/simple_shader.frag.spv", pipelineConfig);
    };

    void VulkanPipeline::renderGameObjects(VkCommandBuffer commandBuffer, std::vector<Core::GameObject>& gameObjects, const Core::Camera& camera)
    {
      pipeline->bind(commandBuffer);

      // Loop over game objects
      for(auto& obj : gameObjects)
        {
          // NOTE: Object rotation should be handled by game logic, not rendering
          // TODO: Remove these lines once proper update system is in place
          obj.transform.rotation.y = glm::mod(obj.transform.rotation.y + 0.001f, glm::two_pi<float>());
          obj.transform.rotation.x = glm::mod(obj.transform.rotation.x + 0.0005f, glm::two_pi<float>());

          SimplePushConstantData push{};
          // Order must match the uniform push constant in the shader
          push.modelMatrix = obj.transform.mat4();
          push.viewMatrix = camera.getView();
          push.projectionMatrix = camera.getProjection();

          vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                             0, sizeof(SimplePushConstantData), &push);

          obj.model->bind(commandBuffer);
          obj.model->draw(commandBuffer);
        }
    };

  } // namespace Renderer
} // namespace GameEngine
