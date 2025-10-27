/**
 * @file components.cpp
 * @brief Component implementations
 */

#include "components.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace WildCore_Engine
{
  namespace Components
  {
    glm::mat4 Transform::getMatrix() const
    {
      glm::mat4 mat = glm::mat4(1.0f);
      mat = glm::translate(mat, position);
      mat = glm::rotate(mat, rotation.x, glm::vec3(1, 0, 0));
      mat = glm::rotate(mat, rotation.y, glm::vec3(0, 1, 0));
      mat = glm::rotate(mat, rotation.z, glm::vec3(0, 0, 1));
      mat = glm::scale(mat, scale);
      return mat;
    }
    
    void BoundingBox::getWorldAABB(const Transform& transform, glm::vec3& outMin, glm::vec3& outMax) const
    {
      // Transform all 8 corners of the local AABB to world space
      glm::mat4 worldMatrix = transform.getMatrix();
      
      glm::vec3 corners[8] = {
        glm::vec3(min.x, min.y, min.z),
        glm::vec3(max.x, min.y, min.z),
        glm::vec3(min.x, max.y, min.z),
        glm::vec3(max.x, max.y, min.z),
        glm::vec3(min.x, min.y, max.z),
        glm::vec3(max.x, min.y, max.z),
        glm::vec3(min.x, max.y, max.z),
        glm::vec3(max.x, max.y, max.z)
      };
      
      // Initialize with first transformed corner
      glm::vec4 transformed = worldMatrix * glm::vec4(corners[0], 1.0f);
      outMin = outMax = glm::vec3(transformed);
      
      // Find min/max of all transformed corners
      for (int i = 1; i < 8; i++)
      {
        transformed = worldMatrix * glm::vec4(corners[i], 1.0f);
        glm::vec3 worldPos = glm::vec3(transformed);
        
        outMin = glm::min(outMin, worldPos);
        outMax = glm::max(outMax, worldPos);
      }
    }
    
  } // namespace Components
} // namespace WildCore_Engine