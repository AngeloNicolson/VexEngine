#pragma once

#include <array>
#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

namespace GameEngine::Renderer
{

/**
 * @brief GPU-ready interleaved vertex format.
 *
 * This struct represents ONE vertex with all attributes packed together.
 * Used as the GPU-side format - the Mesh class stores SoA on CPU and
 * packs to this format when uploading to the GPU.
 *
 * Memory layout (32 bytes total):
 * - position: bytes 0-11  (vec3)
 * - color:    bytes 12-23 (vec3)
 * - uv:       bytes 24-31 (vec2)
 *
 * GPU prefers interleaved because vertex shaders need all attributes
 * for one vertex simultaneously.
 */
struct InterleavedVertex
{
    glm::vec3 position;  ///< Vertex position in 3D space
    glm::vec3 color;     ///< Vertex color (RGB)
    glm::vec2 uv;        ///< Texture coordinates

    /**
     * @brief Returns the vertex buffer binding description.
     *
     * Tells Vulkan how to read vertices from the buffer:
     * - Binding slot 0
     * - 32 bytes per vertex (stride)
     * - Advance per-vertex (not per-instance)
     *
     * @return VkVertexInputBindingDescription for this vertex format.
     */
    static VkVertexInputBindingDescription getBindingDescription()
    {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(InterleavedVertex);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return bindingDescription;
    }

    /**
     * @brief Returns attribute descriptions for position, color, and UV.
     *
     * Maps each attribute to its shader location and byte offset:
     * - location 0: position (vec3, offset 0)
     * - location 1: color (vec3, offset 12)
     * - location 2: uv (vec2, offset 24)
     *
     * @return Array of 3 attribute descriptions.
     */
    static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions()
    {
        std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};

        // Position: location 0, offset 0
        attributeDescriptions[0].binding = 0;
        attributeDescriptions[0].location = 0;
        attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributeDescriptions[0].offset = offsetof(InterleavedVertex, position);

        // Color: location 1, offset 12
        attributeDescriptions[1].binding = 0;
        attributeDescriptions[1].location = 1;
        attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributeDescriptions[1].offset = offsetof(InterleavedVertex, color);

        // UV: location 2, offset 24
        attributeDescriptions[2].binding = 0;
        attributeDescriptions[2].location = 2;
        attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
        attributeDescriptions[2].offset = offsetof(InterleavedVertex, uv);

        return attributeDescriptions;
    }
};

} // namespace GameEngine::Renderer
