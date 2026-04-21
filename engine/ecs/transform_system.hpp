#pragma once

#include "transform_types.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include <string>
#include <unordered_map>

namespace GameEngine::ECS
{

/**
 * @brief DOD Transform System using Structure of Arrays (SoA) storage.
 *
 * Inspired by Frostbite's "Culling the Battlefield" architecture.
 * All transform data is stored in parallel arrays for cache-efficient
 * batch processing.
 *
 * @section architecture Architecture (Hybrid B+C)
 *
 * The system owns all transform data. Meshes are linked via MeshID:
 *
 *   TransformSystem:
 *   Index:        [0]      [1]      [2]      [3]
 *   positions:    player   mech     arm      weapon
 *   meshIDs:      m_human  m_mech   m_arm    m_gun
 *   parentIdx:    -1       -1       1        2
 *
 * @section hot_cold_separation Hot/Cold Data Separation
 *
 * - HOT:  worldMatrices (read every frame for rendering)
 * - WARM: positions, rotations, scales (read often, write sometimes)
 * - COLD: parentIndices, meshIDs (rarely change)
 *
 * @section hierarchy Hierarchy
 *
 * Parent-child relationships stored as indices, not pointers.
 * Entities must be sorted topologically (parents before children)
 * for single-pass world matrix computation.
 */
class TransformSystem
{
  public:
    TransformSystem() = default;
    ~TransformSystem() = default;

    // No copying - owns all transform data
    TransformSystem(const TransformSystem&) = delete;
    TransformSystem& operator=(const TransformSystem&) = delete;

    // ===== LIFECYCLE =====

    /**
     * @brief Creates a new transform at origin with default values.
     * @return Handle to the new transform.
     */
    TransformID create();

    /**
     * @brief Creates a named transform for quick lookup.
     * @param name Unique name (e.g., "player", "camera").
     * @return Handle to the new transform.
     */
    TransformID createNamed(const std::string& name);

    /**
     * @brief Destroys a transform, freeing its slot.
     * @param id Transform to destroy.
     *
     * Uses swap-and-pop for O(1) removal while keeping arrays contiguous.
     */
    void destroy(TransformID id);

    // ===== SETTERS (mark dirty automatically) =====

    void setPosition(TransformID id, const glm::vec3& position);
    void setRotation(TransformID id, const glm::quat& rotation);
    void setScale(TransformID id, const glm::vec3& scale);
    void setScale(TransformID id, float uniformScale);

    /**
     * @brief Sets parent, recomputing local transform to maintain world position.
     * @param id Child transform.
     * @param parent New parent (NO_PARENT for root).
     */
    void setParent(TransformID id, int32_t parent);

    /**
     * @brief Links a mesh to this transform for rendering.
     * @param id Transform to link.
     * @param meshID Mesh to render (INVALID_MESH for none).
     */
    void setMesh(TransformID id, MeshID meshID);

    // ===== RELATIVE MODIFICATIONS =====

    void translate(TransformID id, const glm::vec3& delta);
    void rotate(TransformID id, const glm::quat& delta);

    // ===== GETTERS =====

    const glm::vec3& getPosition(TransformID id) const;
    const glm::quat& getRotation(TransformID id) const;
    const glm::vec3& getScale(TransformID id) const;
    int32_t getParent(TransformID id) const;
    MeshID getMesh(TransformID id) const;

    /**
     * @brief Gets computed world matrix (call updateDirty() first!).
     */
    const glm::mat4& getWorldMatrix(TransformID id) const;

    /**
     * @brief Extracts world position from world matrix.
     */
    glm::vec3 getWorldPosition(TransformID id) const;

    /**
     * @brief Looks up a named transform.
     * @param name Name given at creation.
     * @return TransformID or INVALID_TRANSFORM if not found.
     */
    TransformID findByName(const std::string& name) const;

    // ===== SYSTEM UPDATE =====

    /**
     * @brief Recomputes world matrices for all dirty transforms.
     *
     * Call once per frame before rendering. Processes in index order,
     * which must be topologically sorted (parents before children).
     */
    void updateDirty();

    /**
     * @brief Forces recomputation of all world matrices.
     */
    void updateAll();

    // ===== QUERIES =====

    size_t count() const { return m_count; }
    bool isValid(TransformID id) const { return id < m_count; }

    // ===== DIRECT ARRAY ACCESS (for batch operations) =====

    const std::vector<glm::mat4>& worldMatrices() const { return m_worldMatrices; }
    const std::vector<MeshID>& meshIDs() const { return m_meshIDs; }
    const std::vector<int32_t>& parentIndices() const { return m_parentIndices; }

  private:
    // ===== HOT DATA (every frame) =====
    std::vector<glm::mat4> m_worldMatrices;

    // ===== WARM DATA (frequent access) =====
    std::vector<glm::vec3> m_positions;
    std::vector<glm::quat> m_rotations;
    std::vector<glm::vec3> m_scales;

    // ===== COLD DATA (rare changes) =====
    std::vector<int32_t> m_parentIndices;
    std::vector<DirtyFlags> m_dirtyFlags;
    std::vector<MeshID> m_meshIDs;

    // ===== AUXILIARY =====
    std::unordered_map<std::string, TransformID> m_namedEntities;

    size_t m_count = 0;

    // ===== INTERNAL =====

    void computeWorldMatrix(TransformID id);
    void markDirty(TransformID id, DirtyFlags flags);
    void markChildrenDirty(TransformID parentID);
};

} // namespace GameEngine::ECS
