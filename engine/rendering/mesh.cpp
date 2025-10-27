#include "mesh.hpp"

// std
#include <cassert>
#include <cstring>

namespace GameEngine
{
  namespace Graphics
  {
    Mesh::Mesh(VulkanDevice& device, const std::vector<Vertex>& vertices) : vulkanDevice{device}
    {
      createVertexBuffers(vertices);
    };

    Mesh::~Mesh()
    {
      vkDestroyBuffer(vulkanDevice.device(), vertexBuffer, nullptr);
      vkFreeMemory(vulkanDevice.device(), vertexBufferMemory, nullptr);
    }

    void Mesh::createVertexBuffers(const std::vector<Vertex>& vertices)
    {
      vertexCount = static_cast<uint32_t>(vertices.size());
      assert(vertexCount >= 3 && "Vertex count must be at least 3");
      // This gives the the total amount of bytes required for the vertex buffer to store all the vertices of the model
      VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;
      vulkanDevice.createBuffer(bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                vertexBuffer, vertexBufferMemory);
      void* data;
      vkMapMemory(vulkanDevice.device(), vertexBufferMemory, 0, bufferSize, 0, &data);
      // Take the vertices data and copy it to the Host mapped memory regeon (CPU)
      memcpy(data, vertices.data(), static_cast<size_t>(bufferSize));
      vkUnmapMemory(vulkanDevice.device(), vertexBufferMemory);
    }

    void Mesh::draw(VkCommandBuffer commandBuffer) { vkCmdDraw(commandBuffer, vertexCount, 1, 0, 0); }

    void Mesh::bind(VkCommandBuffer commandBuffer)
    {
      VkBuffer buffers[] = {vertexBuffer};
      VkDeviceSize offsets[] = {0};
      vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);
    }

    std::vector<VkVertexInputBindingDescription> Mesh::Vertex::getBindingDescriptions()
    {
      std::vector<VkVertexInputBindingDescription> bindingDescriptions(2);
      
      // Binding 0: Per-vertex data
      bindingDescriptions[0].binding = 0;
      bindingDescriptions[0].stride = sizeof(Vertex);
      bindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
      
      // Binding 1: Per-instance data (transform matrix)
      bindingDescriptions[1].binding = 1;
      bindingDescriptions[1].stride = sizeof(glm::mat4);
      bindingDescriptions[1].inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;
      
      return bindingDescriptions;
    }

    std::vector<VkVertexInputAttributeDescription> Mesh::Vertex::getAttributeDescriptions()
    {
      std::vector<VkVertexInputAttributeDescription> attributeDescriptions(6);  // 2 vertex + 4 instance

      // Per-vertex attributes from binding 0
      // Location 0: position
      attributeDescriptions[0].binding = 0;
      attributeDescriptions[0].location = 0;
      attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
      attributeDescriptions[0].offset = offsetof(Vertex, position);
      
      // Location 1: color
      attributeDescriptions[1].binding = 0;
      attributeDescriptions[1].location = 1;
      attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
      attributeDescriptions[1].offset = offsetof(Vertex, color);

      // Per-instance attributes from binding 1 (mat4 = 4 x vec4)
      // Location 2-5: instance transform matrix columns
      for (uint32_t i = 0; i < 4; i++)
      {
          attributeDescriptions[2 + i].binding = 1;
          attributeDescriptions[2 + i].location = 2 + i;
          attributeDescriptions[2 + i].format = VK_FORMAT_R32G32B32A32_SFLOAT;
          attributeDescriptions[2 + i].offset = static_cast<uint32_t>(i * sizeof(glm::vec4));
      }

      return attributeDescriptions;
    }

  } // namespace Graphics

} // namespace GameEngine
