/**
 * @file vulkan_pipeline.cpp
 * @brief Low-level Vulkan rendering pipeline implementation
 *
 * Implements the core Vulkan rendering functionality including pipeline
 * creation, shader binding, and draw command execution. This is a pure
 * rendering layer with no game logic or entity management.
 */

#include "render_pipeline.hpp"

// std
#include <cstring>
#include <iostream>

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

VulkanPipeline::VulkanPipeline(Graphics::VulkanDevice &device,
                               VkRenderPass renderPass)
    : vulkanDevice{device}
{
    createPipelineLayout();
    createPipeline(renderPass);
}

VulkanPipeline::~VulkanPipeline()
{
    cleanupInstanceBuffer();
    vkDestroyPipelineLayout(vulkanDevice.device(), pipelineLayout, nullptr);
}

// Pipeline Layout
void VulkanPipeline::createPipelineLayout()
{
    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags =
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(SimplePushConstantData);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{}; // struct

    // Struct member variables
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 0;
    pipelineLayoutInfo.pSetLayouts = nullptr;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(vulkanDevice.device(), &pipelineLayoutInfo,
                               nullptr, &pipelineLayout) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create pipeline layout!");
    };
}

// Pipeline
void VulkanPipeline::createPipeline(VkRenderPass renderPass)
{
    assert(pipelineLayout != nullptr &&
           "Cannot create pipeline before pipeline layout");

    Graphics::PipelineConfigInfo pipelineConfig{};
    Graphics::GraphicsPipeline::defaultPipelineConfigInfo(pipelineConfig);
    pipelineConfig.renderPass = renderPass;
    pipelineConfig.pipelineLayout = pipelineLayout;
    pipeline = std::make_unique<Graphics::GraphicsPipeline>(
        vulkanDevice, "shaders/simple_shader.vert.spv",
        "shaders/simple_shader.frag.spv", pipelineConfig);
    
    // Instance buffer will be created on demand
};

void VulkanPipeline::renderGameObjects(
    VkCommandBuffer commandBuffer, std::vector<Core::GameObject> &gameObjects,
    const WildCore_Engine::Rendering::View &view)
{
    if (gameObjects.empty())
        return;

    pipeline->bind(commandBuffer);

    // Check if all objects share the same mesh (for instancing)
    bool canInstance = true;
    auto* firstMesh = gameObjects[0].model.get();
    for (size_t i = 1; i < gameObjects.size(); i++)
    {
        if (gameObjects[i].model.get() != firstMesh)
        {
            canInstance = false;
            break;
        }
    }

    if (canInstance && gameObjects.size() > 1)
    {
        // INSTANCED RENDERING PATH
        // Ensure buffer is large enough and update with transforms
        ensureInstanceBufferCapacity(gameObjects.size());
        updateInstanceBuffer(gameObjects);

        // Bind vertex buffer (mesh) and instance buffer
        gameObjects[0].model->bind(commandBuffer);
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 1, 1, &instanceBuffer, offsets);

        // Push constants for view/projection only
        SimplePushConstantData push{};
        push.modelMatrix = glm::mat4(1.0f); // Identity, not used in instanced path
        push.viewMatrix = view.viewMatrix;
        push.projectionMatrix = view.projectionMatrix;
        vkCmdPushConstants(commandBuffer, pipelineLayout,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                          0, sizeof(SimplePushConstantData), &push);

        // Single instanced draw call
        vkCmdDraw(commandBuffer,
                  gameObjects[0].model->getVertexCount(),
                  static_cast<uint32_t>(gameObjects.size()),
                  0, 0);
    }
    else
    {
        // TRADITIONAL RENDERING PATH (for different meshes or single objects)
        for(auto& obj : gameObjects)
        {
            // Rotation animation removed for performance

            SimplePushConstantData push{};
            push.modelMatrix = obj.transform.mat4();
            push.viewMatrix = view.viewMatrix;
            push.projectionMatrix = view.projectionMatrix;

            vkCmdPushConstants(commandBuffer, pipelineLayout,
                              VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                              0, sizeof(SimplePushConstantData), &push);

            obj.model->bind(commandBuffer);
            obj.model->draw(commandBuffer);
        }
    }
}

void VulkanPipeline::ensureInstanceBufferCapacity(size_t requiredInstances)
{
    // Only reallocate if we need more capacity
    if (requiredInstances <= currentInstanceCapacity)
        return;
    
    // Clean up old buffer if it exists
    cleanupInstanceBuffer();
    
    // Calculate new capacity with growth factor
    size_t newCapacity = requiredInstances;
    if (newCapacity < 1000) newCapacity = 1000;  // Minimum 1k
    else if (newCapacity < 100000) newCapacity = newCapacity * 2;  // Double up to 100k
    else newCapacity = newCapacity + 50000;  // Then grow by 50k chunks
    
    // Cap at maximum
    if (newCapacity > 10000000) newCapacity = 10000000;
    
    currentInstanceCapacity = newCapacity;
    instanceBufferSize = sizeof(glm::mat4) * newCapacity;
    
    // Create new buffer with persistent mapping
    vulkanDevice.createBuffer(
        instanceBufferSize,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        instanceBuffer,
        instanceBufferMemory);
    
    // Map memory persistently
    vkMapMemory(vulkanDevice.device(), instanceBufferMemory, 0, instanceBufferSize, 0, &mappedInstanceMemory);
}

void VulkanPipeline::cleanupInstanceBuffer()
{
    if (mappedInstanceMemory)
    {
        vkUnmapMemory(vulkanDevice.device(), instanceBufferMemory);
        mappedInstanceMemory = nullptr;
    }
    if (instanceBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(vulkanDevice.device(), instanceBuffer, nullptr);
        instanceBuffer = VK_NULL_HANDLE;
    }
    if (instanceBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(vulkanDevice.device(), instanceBufferMemory, nullptr);
        instanceBufferMemory = VK_NULL_HANDLE;
    }
    currentInstanceCapacity = 0;
    instanceBufferSize = 0;
}

void VulkanPipeline::renderVisibleGameObjects(VkCommandBuffer commandBuffer, 
                                             std::vector<Core::GameObject>& allObjects,
                                             const std::vector<size_t>& visibleIndices,
                                             const WildCore_Engine::Rendering::View& view)
{
    if (visibleIndices.empty())
        return;

    pipeline->bind(commandBuffer);

    // Check if all visible objects share the same mesh (for instancing)
    bool canInstance = true;
    auto* firstMesh = allObjects[visibleIndices[0]].model.get();
    for (size_t i = 1; i < visibleIndices.size(); i++)
    {
        if (allObjects[visibleIndices[i]].model.get() != firstMesh)
        {
            canInstance = false;
            break;
        }
    }

    if (canInstance && visibleIndices.size() > 1)
    {
        // INSTANCED RENDERING PATH for visible objects
        ensureInstanceBufferCapacity(visibleIndices.size());
        
        // Update instance buffer with only visible objects
        if (mappedInstanceMemory)
        {
            glm::mat4* instanceData = static_cast<glm::mat4*>(mappedInstanceMemory);
            for (size_t i = 0; i < visibleIndices.size(); ++i)
            {
                auto& obj = allObjects[visibleIndices[i]];
                
                // Rotation animation removed for performance
                
                instanceData[i] = obj.transform.mat4();
            }
        }

        // Bind vertex buffer and instance buffer
        allObjects[visibleIndices[0]].model->bind(commandBuffer);
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 1, 1, &instanceBuffer, offsets);

        // Push constants
        SimplePushConstantData push{};
        push.modelMatrix = glm::mat4(1.0f);
        push.viewMatrix = view.viewMatrix;
        push.projectionMatrix = view.projectionMatrix;
        vkCmdPushConstants(commandBuffer, pipelineLayout,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                          0, sizeof(SimplePushConstantData), &push);

        // Single instanced draw call for all visible objects
        static int drawCount = 0;
        if (++drawCount % 60 == 0)
        {
          std::cout << "[VulkanPipeline] Drawing " << visibleIndices.size() << " instances with " 
                    << allObjects[visibleIndices[0]].model->getVertexCount() << " vertices each\n";
        }
        
        vkCmdDraw(commandBuffer,
                  allObjects[visibleIndices[0]].model->getVertexCount(),
                  static_cast<uint32_t>(visibleIndices.size()),
                  0, 0);
    }
    else
    {
        // TRADITIONAL RENDERING PATH
        for(size_t idx : visibleIndices)
        {
            auto& obj = allObjects[idx];
            
            // Rotation animation removed for performance
            
            obj.model->bind(commandBuffer);
            
            SimplePushConstantData push{};
            push.modelMatrix = obj.transform.mat4();
            push.viewMatrix = view.viewMatrix;
            push.projectionMatrix = view.projectionMatrix;
            
            vkCmdPushConstants(
                commandBuffer, pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                0, sizeof(SimplePushConstantData), &push);
            
            obj.model->draw(commandBuffer);
        }
    }
}

void VulkanPipeline::updateInstanceBuffer(std::vector<Core::GameObject>& gameObjects)
{
    if (!mappedInstanceMemory || gameObjects.empty())
        return;
    
    // Direct write to persistently mapped memory (no allocation)
    glm::mat4* instanceData = static_cast<glm::mat4*>(mappedInstanceMemory);
    
    for (size_t i = 0; i < gameObjects.size(); ++i)
    {
        auto& obj = gameObjects[i];
        
        // Rotation animation removed for performance
        
        instanceData[i] = obj.transform.mat4();
    }
}

} // namespace Renderer
} // namespace GameEngine
