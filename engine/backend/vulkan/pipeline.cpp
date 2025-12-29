#include "pipeline.hpp"

#include <iostream>
#include <fstream>
#include <stdexcept>

namespace GameEngine::Graphics
{
// Take a filepath and return the bytes
std::vector<char> readFile(const std::string& filepath)
{
    std::ifstream file(filepath,
                       std::ios::binary |
                           std::ios::ate); // Get start and end of bytes for file size
    if (!file.is_open())
    {
        throw std::runtime_error("failed to open file: " + filepath);
    }

    size_t fileSize = static_cast<size_t>(file.tellg());

    std::vector<char> buffer(fileSize); // large enought to hold file bytes

    // Read all bytes into buffer
    file.seekg(0);
    file.read(buffer.data(), fileSize);

    return buffer;
}

Pipeline::Pipeline(VulkanDevice& device, VkRenderPass renderPass, const std::string& shaderPath)
    : device(device)
{
    createPipeline(renderPass, shaderPath);
}

Pipeline::~Pipeline()
{
    vkDestroyPipeline(device.device(), graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
}

void Pipeline::createPipeline(VkRenderPass renderPass, const std::string& shaderPath)
{
    auto vertCode = readFile(shaderPath + "/triangle.vert.spv");
    auto fragCode = readFile(shaderPath + "/triangle.frag.spv");

    std::cout << "Loaded vertex shader: " << vertCode.size() << " bytes\n";
    std::cout << "Loaded fragment shader: " << fragCode.size() << " bytes\n";
}
} // namespace GameEngine::Graphics
