#pragma once

#include "../backend/vulkan/device.hpp"
#include "vertex.hpp"

#include <glm/glm.hpp>
#include <vector>

namespace GameEngine::Renderer
{

/**
 * @brief DOD-aligned mesh class using Structure of Arrays (SoA) storage.
 *
 * Stores vertex attributes in separate contiguous arrays on the CPU
 * for cache-friendly iteration and batch processing. Packs to interleaved
 * format when uploading to GPU.
 *
 * @section dod_rationale DOD Rationale
 * - CPU side uses SoA for cache-efficient iteration over single attributes
 * - GPU side uses interleaved (AoS) because vertex shaders need all attributes together
 * - Dirty flag avoids redundant GPU uploads
 * - Staging buffer pattern for optimal GPU memory placement
 *
 * @section memory_layout Memory Layout
 * CPU (SoA):
 *   positions: [p0, p1, p2, ...]  (contiguous vec3s)
 *   colors:    [c0, c1, c2, ...]  (contiguous vec3s)
 *   uvs:       [u0, u1, u2, ...]  (contiguous vec2s)
 *
 * GPU (Interleaved):
 *   [p0|c0|u0][p1|c1|u1][p2|c2|u2]...
 */
class Mesh
{
  public:
    /**
     * @brief Constructs a mesh bound to a Vulkan device.
     * @param device Reference to VulkanDevice for buffer allocation.
     */
    explicit Mesh(Graphics::VulkanDevice& device);

    /**
     * @brief Destroys mesh and frees GPU resources.
     */
    ~Mesh();

    // No copying or moving - GPU resources bound to device reference
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&&) = delete;
    Mesh& operator=(Mesh&&) = delete;

    /**
     * @brief Sets all vertex positions (replaces existing).
     * @param pos Vector of 3D positions.
     */
    void setPositions(const std::vector<glm::vec3>& pos);

    /**
     * @brief Sets all vertex colors (replaces existing).
     * @param col Vector of RGB colors.
     */
    void setColors(const std::vector<glm::vec3>& col);

    /**
     * @brief Sets all vertex UVs (replaces existing).
     * @param uv Vector of texture coordinates.
     */
    void setUVs(const std::vector<glm::vec2>& uv);

    /**
     * @brief Adds a single vertex with all attributes.
     * @param pos 3D position.
     * @param col RGB color.
     * @param uv Texture coordinate.
     */
    void addVertex(const glm::vec3& pos, const glm::vec3& col, const glm::vec2& uv);

    /**
     * @brief Uploads mesh data to GPU if dirty.
     *
     * Packs SoA data into interleaved format, uses staging buffer
     * to transfer to device-local memory for optimal GPU access.
     */
    void uploadToGPU();

    /**
     * @brief Binds the vertex buffer for rendering.
     * @param commandBuffer Active command buffer to record binding.
     */
    void bind(VkCommandBuffer commandBuffer) const;

    /**
     * @brief Records a draw command for this mesh.
     * @param commandBuffer Active command buffer to record draw.
     */
    void draw(VkCommandBuffer commandBuffer) const;

    /**
     * @brief Returns the number of vertices.
     * @return Vertex count.
     */
    size_t vertexCount() const { return positions.size(); }

    /**
     * @brief Checks if mesh needs GPU re-upload.
     * @return True if data changed since last upload.
     */
    bool isDirty() const { return dirty; }

  private:
    Graphics::VulkanDevice& device; ///< Device for Vulkan operations

    // SoA CPU storage - cache-friendly for batch operations
    std::vector<glm::vec3> positions; ///< Vertex positions
    std::vector<glm::vec3> colors;    ///< Vertex colors
    std::vector<glm::vec2> uvs;       ///< Texture coordinates

    // GPU resources
    VkBuffer vertexBuffer = VK_NULL_HANDLE;             ///< Device-local vertex buffer
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE; ///< GPU memory backing the buffer

    // State tracking
    bool dirty = true;         ///< True when CPU data differs from GPU
    size_t gpuVertexCount = 0; ///< Vertices currently on GPU (for reallocation check)
};

} // namespace GameEngine::Renderer
