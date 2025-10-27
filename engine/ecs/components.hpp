/**
 * @file components.hpp
 * @brief Component definitions for the Entity Component System
 * @author Angelo Nicolson
 * @date 2024
 * 
 * This file contains all component types used in the ECS architecture.
 * Components are plain data structures (POD) designed for cache efficiency
 * and data-oriented design principles.
 */

#pragma once

#include <glm/glm.hpp>
#include <memory>
#include "rendering/mesh.hpp"

namespace WildCore_Engine
{
  namespace Components
  {
    /**
     * @struct Transform
     * @brief Component for entity position, rotation, and scale
     */
    struct Transform
    {
      glm::vec3 position{0.0f};
      glm::vec3 rotation{0.0f};  // Euler angles
      glm::vec3 scale{1.0f};
      
      // Get transform matrix
      glm::mat4 getMatrix() const;
    };
    
    /**
     * @struct BoundingBox
     * @brief Axis-aligned bounding box for frustum culling
     */
    struct BoundingBox
    {
      glm::vec3 min{-0.5f};  ///< Minimum corner (local space)
      glm::vec3 max{0.5f};   ///< Maximum corner (local space)
      
      // Get world space AABB from transform
      void getWorldAABB(const Transform& transform, glm::vec3& outMin, glm::vec3& outMax) const;
    };
    
    /**
     * @struct MeshRenderer
     * @brief Component for rendering 3D meshes
     */
    struct MeshRenderer
    {
      std::shared_ptr<GameEngine::Graphics::Mesh> mesh;  ///< Mesh data on GPU
      glm::vec3 color{1.0f};                            ///< Mesh color tint
    };
    
    /**
     * @struct Tag
     * @brief Component for entity identification
     */
    struct Tag
    {
      std::string name;  ///< Entity name/identifier
    };
    
    /**
     * @struct Velocity
     * @brief Component for physics movement
     */
    struct Velocity
    {
      glm::vec3 linear{0.0f};   ///< Linear velocity (m/s)
      glm::vec3 angular{0.0f};  ///< Angular velocity (rad/s)
    };
    
    /**
     * @struct MechController
     * @brief Component for mech movement control
     * 
     * Planned for future mech game implementation
     */
    struct MechController
    {
      float walkSpeed = 5.0f;   ///< Walking speed (m/s)
      float runSpeed = 10.0f;   ///< Running speed (m/s)
      float turnSpeed = 2.0f;   ///< Turn speed (rad/s)
      bool isGrounded = true;   ///< Ground contact flag
    };
    
    /**
     * @struct Health
     * @brief Component for entity health/damage
     */
    struct Health
    {
      float current = 100.0f;  ///< Current health points
      float max = 100.0f;      ///< Maximum health points
    };
    
  } // namespace Components
} // namespace WildCore_Engine