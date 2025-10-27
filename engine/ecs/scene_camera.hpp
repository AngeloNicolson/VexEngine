/**
 * @file scene_camera.hpp
 * @brief Camera component for scene entities
 */

#pragma once

#include <glm/glm.hpp>
#include "../rendering/view.hpp"

namespace WildCore_Engine
{
  namespace Components
  {
    /**
     * @struct SceneCamera
     * @brief Represents a camera placed in the scene that can be visualized
     */
    struct SceneCamera
    {
      // Camera properties
      float fov = 45.0f;
      float nearPlane = 0.1f;
      float farPlane = 100.0f;
      
      // The view this camera would produce
      Rendering::View view;
      
      // Visualization properties
      bool showFrustum = true;
      glm::vec3 frustumColor{1.0f, 0.0f, 0.0f}; // Red by default
      
      /**
       * @brief Update the view based on entity transform
       */
      void updateView(const glm::vec3& position, const glm::vec3& forward, const glm::vec3& up)
      {
        view.position = position;
        view.forward = forward;
        view.up = up;
        view.right = glm::normalize(glm::cross(forward, up));
        view.fov = fov;
        view.nearPlane = nearPlane;
        view.farPlane = farPlane;
        view.updateViewMatrix();
      }
      
      /**
       * @brief Get the 8 corners of the frustum in world space
       */
      void getFrustumCorners(glm::vec3 corners[8]) const
      {
        float aspect = view.aspectRatio;
        float tanHalfFov = tan(glm::radians(fov / 2.0f));
        
        // Near plane dimensions
        float nearHeight = 2.0f * tanHalfFov * nearPlane;
        float nearWidth = nearHeight * aspect;
        
        // Far plane dimensions
        float farHeight = 2.0f * tanHalfFov * farPlane;
        float farWidth = farHeight * aspect;
        
        glm::vec3 pos = view.position;
        glm::vec3 fwd = view.forward;
        glm::vec3 right = view.right;
        glm::vec3 up = view.up;
        
        // Near plane corners
        glm::vec3 nearCenter = pos + fwd * nearPlane;
        corners[0] = nearCenter - right * (nearWidth * 0.5f) - up * (nearHeight * 0.5f); // Near bottom-left
        corners[1] = nearCenter + right * (nearWidth * 0.5f) - up * (nearHeight * 0.5f); // Near bottom-right
        corners[2] = nearCenter + right * (nearWidth * 0.5f) + up * (nearHeight * 0.5f); // Near top-right
        corners[3] = nearCenter - right * (nearWidth * 0.5f) + up * (nearHeight * 0.5f); // Near top-left
        
        // Far plane corners
        glm::vec3 farCenter = pos + fwd * farPlane;
        corners[4] = farCenter - right * (farWidth * 0.5f) - up * (farHeight * 0.5f); // Far bottom-left
        corners[5] = farCenter + right * (farWidth * 0.5f) - up * (farHeight * 0.5f); // Far bottom-right
        corners[6] = farCenter + right * (farWidth * 0.5f) + up * (farHeight * 0.5f); // Far top-right
        corners[7] = farCenter - right * (farWidth * 0.5f) + up * (farHeight * 0.5f); // Far top-left
      }
    };
    
  } // namespace Components
} // namespace WildCore_Engine