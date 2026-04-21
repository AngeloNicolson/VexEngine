#pragma once

#include "device.hpp"
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace GameEngine::Graphics
{

/**
 * @brief Reads a binary file and returns its contents as bytes.
 * @param filepath Path to the file to read.
 * @return Vector containing the raw bytes of the file.
 */
std::vector<char> readFile(const std::string& filepath);

/**
 * @brief Manages a Vulkan graphics pipeline.
 *
 * Handles shader loading, pipeline creation, and cleanup.
 * The pipeline defines how vertices are transformed and pixels are colored.
 */
class Pipeline
{
  public:
    /**
     * @brief Creates a graphics pipeline.
     * @param device Reference to the Vulkan device.
     * @param renderPass The render pass this pipeline will be used with.
     * @param shaderPath Path to the folder containing compiled .spv shader files.
     */
    Pipeline(VulkanDevice& device, VkRenderPass renderPass, const std::string& shaderPath);

    ~Pipeline();

    // No copying
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    /**
     * @brief Binds the pipeline to a command buffer.
     * @param commandBuffer The command buffer to bind to.
     */
    void bind(VkCommandBuffer commandBuffer);

    /**
     * @brief Pushes MVP matrix to the shader via push constants.
     * @param commandBuffer Active command buffer.
     * @param mvp Model-View-Projection matrix.
     */
    void pushMVP(VkCommandBuffer commandBuffer, const glm::mat4& mvp);

    VkPipeline getPipeline() const { return graphicsPipeline; }
    VkPipelineLayout getLayout() const { return pipelineLayout; }

  private:
    VulkanDevice& device;                ///< Reference to the Vulkan device
    VkPipeline graphicsPipeline;         ///< Handle to the Vulkan graphics pipeline
    VkPipelineLayout pipelineLayout;     ///< Handle to the pipeline layout

    /**
     * @brief Creates a shader module from SPIR-V bytecode.
     * @param code The compiled shader bytecode.
     * @return Handle to the created shader module.
     */
    VkShaderModule createShaderModule(const std::vector<char>& code);

    /**
     * @brief Creates the graphics pipeline with all configuration.
     * @param renderPass The render pass to use.
     * @param shaderPath Path to shader files.
     */
    void createPipeline(VkRenderPass renderPass, const std::string& shaderPath);
};

} // namespace GameEngine::Graphics
