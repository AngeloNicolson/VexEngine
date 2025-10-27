/**
 * @file frustum.hpp
 * @brief Frustum culling for visibility determination
 */

#pragma once

#include <glm/glm.hpp>
#include <array>

namespace WildCore_Engine
{
  namespace Rendering
  {
    /**
     * @class Frustum
     * @brief View frustum for culling objects outside camera view
     */
    class Frustum
    {
    public:
      // Frustum plane indices
      enum Plane
      {
        LEFT = 0,
        RIGHT = 1,
        BOTTOM = 2,
        TOP = 3,
        NEAR = 4,
        FAR = 5
      };
      
      /**
       * @brief Update frustum planes from view-projection matrix
       * @param viewProjection Combined view and projection matrix
       */
      void update(const glm::mat4& viewProjection);
      
      /**
       * @brief Test if AABB is inside or intersects frustum
       * @param min Minimum corner of AABB
       * @param max Maximum corner of AABB
       * @return true if visible, false if culled
       */
      bool isBoxVisible(const glm::vec3& min, const glm::vec3& max) const;
      
      /**
       * @brief Test if sphere is inside or intersects frustum
       * @param center Sphere center
       * @param radius Sphere radius
       * @return true if visible, false if culled
       */
      bool isSphereVisible(const glm::vec3& center, float radius) const;
      
    private:
      // Each plane is vec4(normal.xyz, distance)
      std::array<glm::vec4, 6> planes;
      
      /**
       * @brief Normalize a frustum plane
       */
      void normalizePlane(glm::vec4& plane);
    };
    
  } // namespace Rendering
} // namespace WildCore_Engine