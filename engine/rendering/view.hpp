/**
 * @file view.hpp
 * @brief Frostbite-style View system bundling all rendering data
 */

#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "frustum.hpp"

namespace WildCore_Engine
{
  namespace Rendering
  {
    /**
     * @struct View
     * @brief Contains all data needed to render from a specific viewpoint
     * 
     * Following Frostbite's architecture, this bundles matrices, frustum,
     * and view properties into a single cache-friendly structure.
     */
    struct View
    {
      // Transformation matrices
      glm::mat4 viewMatrix{1.0f};
      glm::mat4 projectionMatrix{1.0f};
      glm::mat4 viewProjectionMatrix{1.0f};  // Cached multiplication
      glm::mat4 inverseViewMatrix{1.0f};      // For skybox/world-space calculations
      
      // Frustum for culling
      Frustum frustum;
      
      // View properties
      glm::vec3 position{0.0f};
      glm::vec3 forward{0.0f, 0.0f, 1.0f};
      glm::vec3 up{0.0f, 1.0f, 0.0f};
      glm::vec3 right{1.0f, 0.0f, 0.0f};
      
      // Projection parameters
      float fov = 45.0f;           // Field of view in degrees
      float aspectRatio = 16.0f/9.0f;
      float nearPlane = 0.1f;
      float farPlane = 1000.0f;
      bool isPerspective = true;   // false for orthographic
      
      // Orthographic parameters (if not perspective)
      float orthoLeft = -10.0f;
      float orthoRight = 10.0f;
      float orthoBottom = -10.0f;
      float orthoTop = 10.0f;
      
      /**
       * @brief Update view matrix from position and orientation
       */
      void updateViewMatrix()
      {
        // Use Vulkan coordinate system: Y-down, Z-forward
        // Flip the up vector for Vulkan's Y-down convention
        glm::vec3 vulkanUp = -up;  // Flip Y-axis for Vulkan
        viewMatrix = glm::lookAt(position, position + forward, vulkanUp);
        inverseViewMatrix = glm::inverse(viewMatrix);
        updateViewProjectionMatrix();
      }
      
      /**
       * @brief Update view matrix from position and target
       */
      void lookAt(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& upVector = glm::vec3(0.0f, 1.0f, 0.0f))
      {
        position = eye;
        forward = glm::normalize(target - eye);
        right = glm::normalize(glm::cross(forward, upVector));
        up = glm::cross(right, forward);
        
        // Apply Vulkan Y-down convention in the view matrix
        glm::vec3 vulkanUp = -upVector;  // Flip Y-axis for Vulkan
        viewMatrix = glm::lookAt(eye, target, vulkanUp);
        inverseViewMatrix = glm::inverse(viewMatrix);
        updateViewProjectionMatrix();
      }
      
      /**
       * @brief Update projection matrix (perspective)
       */
      void setPerspectiveProjection(float fieldOfView, float aspect, float near, float far)
      {
        fov = fieldOfView;
        aspectRatio = aspect;
        nearPlane = near;
        farPlane = far;
        isPerspective = true;
        
        projectionMatrix = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
        // Y-flip removed - handled in view matrix for consistent Vulkan convention
        updateViewProjectionMatrix();
      }
      
      /**
       * @brief Update projection matrix (orthographic)
       */
      void setOrthographicProjection(float left, float right, float bottom, float top, float near, float far)
      {
        orthoLeft = left;
        orthoRight = right;
        orthoBottom = bottom;
        orthoTop = top;
        nearPlane = near;
        farPlane = far;
        isPerspective = false;
        
        projectionMatrix = glm::ortho(left, right, bottom, top, near, far);
        projectionMatrix[1][1] *= -1; // Flip Y for Vulkan
        updateViewProjectionMatrix();
      }
      
      /**
       * @brief Test if a bounding box is visible in this view
       */
      bool isBoxVisible(const glm::vec3& min, const glm::vec3& max) const
      {
        return frustum.isBoxVisible(min, max);
      }
      
      /**
       * @brief Test if a sphere is visible in this view
       */
      bool isSphereVisible(const glm::vec3& center, float radius) const
      {
        return frustum.isSphereVisible(center, radius);
      }
      
    private:
      /**
       * @brief Update cached view-projection matrix and frustum
       */
      void updateViewProjectionMatrix()
      {
        viewProjectionMatrix = projectionMatrix * viewMatrix;
        frustum.update(viewProjectionMatrix);
      }
    };
    
  } // namespace Rendering
} // namespace WildCore_Engine