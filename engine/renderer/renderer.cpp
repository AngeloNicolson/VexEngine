#include "renderer.hpp"

#include <array>
#include <stdexcept>

namespace GameEngine::Renderer
{

Renderer::Renderer(Graphics::VulkanDevice& device, Graphics::SwapChain& swapChain)
    : device(device), swapChain(swapChain)
{
    commandBuffers.resize(swapChain.imageCount());

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = device.getCommandPool();
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());

    if (vkAllocateCommandBuffers(device.device(), &allocInfo, commandBuffers.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to allocate command buffers");
    }
}

Renderer::~Renderer()
{
    vkFreeCommandBuffers(device.device(), device.getCommandPool(),
                         static_cast<uint32_t>(commandBuffers.size()),
                         commandBuffers.data());
}

VkCommandBuffer Renderer::beginFrame()
{
    swapChain.acquireNextImage(&currentImageIndex);

    isFrameStarted = true;
    currentCommandBuffer = commandBuffers[currentFrameIndex];

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(currentCommandBuffer, &beginInfo);

    return currentCommandBuffer;
}

void Renderer::endFrame()
{
    vkEndCommandBuffer(currentCommandBuffer);
    swapChain.submitCommandBuffers(&currentCommandBuffer, &currentImageIndex);

    isFrameStarted = false;
    currentFrameIndex = (currentFrameIndex + 1) % swapChain.imageCount();
}

void Renderer::beginRenderPass()
{
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = swapChain.getRenderPass();
    renderPassInfo.framebuffer = swapChain.getFrameBuffer(currentImageIndex);
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = swapChain.getSwapChainExtent();

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = {{0.01f, 0.01f, 0.01f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};

    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(currentCommandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(swapChain.getSwapChainExtent().width);
    viewport.height = static_cast<float>(swapChain.getSwapChainExtent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(currentCommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{{0, 0}, swapChain.getSwapChainExtent()};
    vkCmdSetScissor(currentCommandBuffer, 0, 1, &scissor);
}

void Renderer::endRenderPass()
{
    vkCmdEndRenderPass(currentCommandBuffer);
}

} // namespace GameEngine::Renderer
