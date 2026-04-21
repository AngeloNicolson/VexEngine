#pragma once

#include <cstdint>
#include <limits>

namespace GameEngine::ECS
{

/**
 * @brief Handle types for the transform system.
 *
 * Using uint32_t indices instead of pointers because:
 * - Indices are stable across reallocations
 * - 4 bytes vs 8 bytes on 64-bit (cache friendly)
 * - Can be stored in SoA arrays efficiently
 * - Easy to serialize/network
 */

/// Index into TransformSystem arrays
using TransformID = uint32_t;

/// Index into mesh storage (links transform to renderable)
using MeshID = uint32_t;

/// Spatial cell for future Planetside-style partitioning
using CellID = uint32_t;

/// Invalid handle sentinel values
constexpr TransformID INVALID_TRANSFORM = std::numeric_limits<TransformID>::max();
constexpr MeshID INVALID_MESH = std::numeric_limits<MeshID>::max();
constexpr CellID INVALID_CELL = std::numeric_limits<CellID>::max();

/// No parent (root entity)
constexpr int32_t NO_PARENT = -1;

/**
 * @brief Dirty flag bits for selective updates.
 *
 * Instead of a single bool, we use flags so we can track
 * what specifically changed (useful for optimizations later).
 */
enum class DirtyFlags : uint8_t
{
    Clean       = 0,
    Position    = 1 << 0,
    Rotation    = 1 << 1,
    Scale       = 1 << 2,
    Parent      = 1 << 3,
    All         = Position | Rotation | Scale | Parent
};

/// Bitwise OR for DirtyFlags
inline DirtyFlags operator|(DirtyFlags a, DirtyFlags b)
{
    return static_cast<DirtyFlags>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

/// Bitwise AND for DirtyFlags
inline DirtyFlags operator&(DirtyFlags a, DirtyFlags b)
{
    return static_cast<DirtyFlags>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

/// Check if any flag is set
inline bool isDirty(DirtyFlags flags)
{
    return static_cast<uint8_t>(flags) != 0;
}

} // namespace GameEngine::ECS
