#include "transform_system.hpp"

#include <algorithm>

namespace GameEngine::ECS
{

// ===== LIFECYCLE =====

TransformID TransformSystem::create()
{
    TransformID id = static_cast<TransformID>(m_count);

    // Expand all arrays
    m_worldMatrices.push_back(glm::mat4(1.0f));
    m_positions.push_back(glm::vec3(0.0f));
    m_rotations.push_back(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)); // Identity quaternion
    m_scales.push_back(glm::vec3(1.0f));
    m_parentIndices.push_back(NO_PARENT);
    m_dirtyFlags.push_back(DirtyFlags::All); // New transforms need computation
    m_meshIDs.push_back(INVALID_MESH);

    ++m_count;
    return id;
}

TransformID TransformSystem::createNamed(const std::string& name)
{
    TransformID id = create();
    m_namedEntities[name] = id;
    return id;
}

void TransformSystem::destroy(TransformID id)
{
    if (!isValid(id)) return;

    // Swap-and-pop: move last element into this slot
    TransformID last = static_cast<TransformID>(m_count - 1);

    if (id != last)
    {
        m_worldMatrices[id] = m_worldMatrices[last];
        m_positions[id] = m_positions[last];
        m_rotations[id] = m_rotations[last];
        m_scales[id] = m_scales[last];
        m_parentIndices[id] = m_parentIndices[last];
        m_dirtyFlags[id] = m_dirtyFlags[last];
        m_meshIDs[id] = m_meshIDs[last];

        // Update any children that had 'last' as parent
        for (size_t i = 0; i < m_count - 1; ++i)
        {
            if (m_parentIndices[i] == static_cast<int32_t>(last))
            {
                m_parentIndices[i] = static_cast<int32_t>(id);
            }
        }

        // Update named entity map if 'last' was named
        for (auto& [name, entityID] : m_namedEntities)
        {
            if (entityID == last)
            {
                entityID = id;
                break;
            }
        }
    }

    // Remove the destroyed entity from named map
    for (auto it = m_namedEntities.begin(); it != m_namedEntities.end(); ++it)
    {
        if (it->second == id)
        {
            m_namedEntities.erase(it);
            break;
        }
    }

    // Shrink arrays
    m_worldMatrices.pop_back();
    m_positions.pop_back();
    m_rotations.pop_back();
    m_scales.pop_back();
    m_parentIndices.pop_back();
    m_dirtyFlags.pop_back();
    m_meshIDs.pop_back();

    --m_count;
}

// ===== SETTERS =====

void TransformSystem::setPosition(TransformID id, const glm::vec3& position)
{
    if (!isValid(id)) return;
    m_positions[id] = position;
    markDirty(id, DirtyFlags::Position);
}

void TransformSystem::setRotation(TransformID id, const glm::quat& rotation)
{
    if (!isValid(id)) return;
    m_rotations[id] = glm::normalize(rotation);
    markDirty(id, DirtyFlags::Rotation);
}

void TransformSystem::setScale(TransformID id, const glm::vec3& scale)
{
    if (!isValid(id)) return;
    m_scales[id] = scale;
    markDirty(id, DirtyFlags::Scale);
}

void TransformSystem::setScale(TransformID id, float uniformScale)
{
    setScale(id, glm::vec3(uniformScale));
}

void TransformSystem::setParent(TransformID id, int32_t parent)
{
    if (!isValid(id)) return;
    if (parent != NO_PARENT && !isValid(static_cast<TransformID>(parent))) return;

    // Prevent self-parenting
    if (parent == static_cast<int32_t>(id)) return;

    // TODO: Prevent circular dependencies

    m_parentIndices[id] = parent;
    markDirty(id, DirtyFlags::Parent);
}

void TransformSystem::setMesh(TransformID id, MeshID meshID)
{
    if (!isValid(id)) return;
    m_meshIDs[id] = meshID;
}

// ===== RELATIVE MODIFICATIONS =====

void TransformSystem::translate(TransformID id, const glm::vec3& delta)
{
    if (!isValid(id)) return;
    m_positions[id] += delta;
    markDirty(id, DirtyFlags::Position);
}

void TransformSystem::rotate(TransformID id, const glm::quat& delta)
{
    if (!isValid(id)) return;
    m_rotations[id] = glm::normalize(delta * m_rotations[id]);
    markDirty(id, DirtyFlags::Rotation);
}

// ===== GETTERS =====

const glm::vec3& TransformSystem::getPosition(TransformID id) const
{
    return m_positions[id];
}

const glm::quat& TransformSystem::getRotation(TransformID id) const
{
    return m_rotations[id];
}

const glm::vec3& TransformSystem::getScale(TransformID id) const
{
    return m_scales[id];
}

int32_t TransformSystem::getParent(TransformID id) const
{
    return m_parentIndices[id];
}

MeshID TransformSystem::getMesh(TransformID id) const
{
    return m_meshIDs[id];
}

const glm::mat4& TransformSystem::getWorldMatrix(TransformID id) const
{
    return m_worldMatrices[id];
}

glm::vec3 TransformSystem::getWorldPosition(TransformID id) const
{
    return glm::vec3(m_worldMatrices[id][3]);
}

TransformID TransformSystem::findByName(const std::string& name) const
{
    auto it = m_namedEntities.find(name);
    if (it != m_namedEntities.end())
    {
        return it->second;
    }
    return INVALID_TRANSFORM;
}

// ===== SYSTEM UPDATE =====

void TransformSystem::updateDirty()
{
    // Process in index order - assumes topological sort (parents before children)
    for (size_t i = 0; i < m_count; ++i)
    {
        if (isDirty(m_dirtyFlags[i]))
        {
            computeWorldMatrix(static_cast<TransformID>(i));
        }
    }
}

void TransformSystem::updateAll()
{
    for (size_t i = 0; i < m_count; ++i)
    {
        computeWorldMatrix(static_cast<TransformID>(i));
    }
}

// ===== INTERNAL =====

void TransformSystem::computeWorldMatrix(TransformID id)
{
    // Build local matrix: T * R * S
    glm::mat4 local = glm::translate(glm::mat4(1.0f), m_positions[id])
                    * glm::mat4_cast(m_rotations[id])
                    * glm::scale(glm::mat4(1.0f), m_scales[id]);

    // Apply parent transform if exists
    int32_t parent = m_parentIndices[id];
    if (parent != NO_PARENT)
    {
        m_worldMatrices[id] = m_worldMatrices[parent] * local;
    }
    else
    {
        m_worldMatrices[id] = local;
    }

    m_dirtyFlags[id] = DirtyFlags::Clean;
}

void TransformSystem::markDirty(TransformID id, DirtyFlags flags)
{
    m_dirtyFlags[id] = m_dirtyFlags[id] | flags;
    markChildrenDirty(id);
}

void TransformSystem::markChildrenDirty(TransformID parentID)
{
    // Find and mark all children as dirty
    // NOTE: This is O(n) - could optimize with child lists if needed
    for (size_t i = 0; i < m_count; ++i)
    {
        if (m_parentIndices[i] == static_cast<int32_t>(parentID))
        {
            m_dirtyFlags[i] = m_dirtyFlags[i] | DirtyFlags::Parent;
            markChildrenDirty(static_cast<TransformID>(i)); // Recursive for grandchildren
        }
    }
}

} // namespace GameEngine::ECS
