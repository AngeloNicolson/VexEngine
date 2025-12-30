#include "mesh.hpp"

#include <cstring>
#include <stdexcept>

namespace GameEngine::Renderer
{

// Constructor
Mesh::Mesh(Graphics::VulkanDevice& device)
    : device(device)
{
}

// Destructor - clean up GPU resources
Mesh::~Mesh()
{
    if (vertexBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(device.device(), vertexBuffer, nullptr);
    }
    if (vertexBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(device.device(), vertexBufferMemory, nullptr);
    }
}

// ============ Setters ============

void Mesh::setPositions(const std::vector<glm::vec3>& pos)
{
    positions = pos;
    dirty = true;
}

void Mesh::setColors(const std::vector<glm::vec3>& col)
{
    colors = col;
    dirty = true;
}

void Mesh::setUVs(const std::vector<glm::vec2>& uv)
{
    uvs = uv;
    dirty = true;
}

void Mesh::addVertex(const glm::vec3& pos, const glm::vec3& col, const glm::vec2& uv)
{
    positions.push_back(pos);
    colors.push_back(col);
    uvs.push_back(uv);
    dirty = true;
}

// ============ GPU Upload ============

void Mesh::uploadToGPU()
{
    if (!dirty || positions.empty())
    {
        return;
    }

    // Step 1: Pack SoA → interleaved
    std::vector<InterleavedVertex> packed(positions.size());
    for (size_t i = 0; i < positions.size(); i++)
    {
        packed[i].position = positions[i];
        packed[i].color = (i < colors.size()) ? colors[i] : glm::vec3(1.0f);
        packed[i].uv = (i < uvs.size()) ? uvs[i] : glm::vec2(0.0f);
    }

    VkDeviceSize bufferSize = sizeof(InterleavedVertex) * packed.size();

    // Step 2: Recreate buffer if vertex count changed
    if (packed.size() != gpuVertexCount)
    {
        // Destroy old buffer if exists
        if (vertexBuffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(device.device(), vertexBuffer, nullptr);
            vkFreeMemory(device.device(), vertexBufferMemory, nullptr);
        }

        // Create device-local vertex buffer
        device.createBuffer(
            bufferSize,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            vertexBuffer,
            vertexBufferMemory);

        gpuVertexCount = packed.size();
    }

    // Step 3: Create staging buffer (CPU-visible)
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    device.createBuffer(
        bufferSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer,
        stagingBufferMemory);

    // Step 4: Copy packed data to staging buffer
    void* data;
    vkMapMemory(device.device(), stagingBufferMemory, 0, bufferSize, 0, &data);
    std::memcpy(data, packed.data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(device.device(), stagingBufferMemory);

    // Step 5: Copy staging → device-local
    device.copyBuffer(stagingBuffer, vertexBuffer, bufferSize);

    // Step 6: Cleanup staging buffer
    vkDestroyBuffer(device.device(), stagingBuffer, nullptr);
    vkFreeMemory(device.device(), stagingBufferMemory, nullptr);

    dirty = false;
}

// ============ Rendering ============

void Mesh::bind(VkCommandBuffer commandBuffer) const
{
    VkBuffer buffers[] = {vertexBuffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);
}

void Mesh::draw(VkCommandBuffer commandBuffer) const
{
    vkCmdDraw(commandBuffer, static_cast<uint32_t>(gpuVertexCount), 1, 0, 0);
}

} // namespace GameEngine::Renderer
