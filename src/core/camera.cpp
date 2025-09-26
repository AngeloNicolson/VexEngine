#include "camera.hpp"

#include <cassert>
#include <limits>

namespace GameEngine
{
  namespace Core
  {
    Camera::Camera()
    {
      updateViewMatrix();
    }

    void Camera::setPerspectiveProjection(float fovy, float aspect, float near, float far)
    {
      assert(glm::abs(aspect - std::numeric_limits<float>::epsilon()) > 0.0f);
      const float tanHalfFovy = tan(fovy / 2.f);
      projectionMatrix = glm::mat4{0.0f};
      projectionMatrix[0][0] = 1.f / (aspect * tanHalfFovy);
      projectionMatrix[1][1] = 1.f / tanHalfFovy;
      projectionMatrix[2][2] = far / (far - near);
      projectionMatrix[2][3] = 1.f;
      projectionMatrix[3][2] = -(far * near) / (far - near);
    }

    void Camera::setOrthographicProjection(float left, float right, float bottom, float top, float near, float far)
    {
      projectionMatrix = glm::mat4{1.0f};
      projectionMatrix[0][0] = 2.f / (right - left);
      projectionMatrix[1][1] = 2.f / (bottom - top);
      projectionMatrix[2][2] = 1.f / (far - near);
      projectionMatrix[3][0] = -(right + left) / (right - left);
      projectionMatrix[3][1] = -(bottom + top) / (bottom - top);
      projectionMatrix[3][2] = -near / (far - near);
    }

    void Camera::setViewDirection(glm::vec3 position, glm::vec3 direction, glm::vec3 up)
    {
      this->position = position;
      
      const glm::vec3 w{glm::normalize(direction)};
      const glm::vec3 u{glm::normalize(glm::cross(w, up))};
      const glm::vec3 v{glm::cross(w, u)};

      viewMatrix = glm::mat4{1.f};
      viewMatrix[0][0] = u.x;
      viewMatrix[1][0] = u.y;
      viewMatrix[2][0] = u.z;
      viewMatrix[0][1] = v.x;
      viewMatrix[1][1] = v.y;
      viewMatrix[2][1] = v.z;
      viewMatrix[0][2] = w.x;
      viewMatrix[1][2] = w.y;
      viewMatrix[2][2] = w.z;
      viewMatrix[3][0] = -glm::dot(u, position);
      viewMatrix[3][1] = -glm::dot(v, position);
      viewMatrix[3][2] = -glm::dot(w, position);

      // Update camera vectors
      forward = w;
      right = u;
      this->up = v;
    }

    void Camera::setViewTarget(glm::vec3 position, glm::vec3 target, glm::vec3 up)
    {
      setViewDirection(position, target - position, up);
    }

    void Camera::setViewYXZ(glm::vec3 position, glm::vec3 rotation)
    {
      this->position = position;
      this->rotation = rotation;
      updateViewMatrix();
    }

    void Camera::moveForward(float amount)
    {
      position += forward * amount;
      updateViewMatrix();
    }

    void Camera::moveRight(float amount)
    {
      position += right * amount;
      updateViewMatrix();
    }

    void Camera::moveUp(float amount)
    {
      position += up * amount;
      updateViewMatrix();
    }

    void Camera::rotate(glm::vec3 deltaRotation)
    {
      rotation += deltaRotation;
      
      // Clamp pitch to prevent camera flipping
      const float maxPitch = glm::radians(89.0f);
      rotation.x = glm::clamp(rotation.x, -maxPitch, maxPitch);
      
      updateViewMatrix();
    }

    void Camera::updateViewMatrix()
    {
      // Create rotation matrix from Euler angles (YXZ order)
      const float c3 = glm::cos(rotation.z);
      const float s3 = glm::sin(rotation.z);
      const float c2 = glm::cos(rotation.x);
      const float s2 = glm::sin(rotation.x);
      const float c1 = glm::cos(rotation.y);
      const float s1 = glm::sin(rotation.y);
      
      // Update camera vectors based on rotation
      forward = glm::vec3{
        s1 * c2,
        s2,
        c1 * c2
      };
      
      right = glm::vec3{
        c1,
        0,
        -s1
      };
      
      up = glm::normalize(glm::cross(right, forward));
      
      // Build view matrix
      viewMatrix = glm::mat4{1.f};
      viewMatrix[0][0] = right.x;
      viewMatrix[1][0] = right.y;
      viewMatrix[2][0] = right.z;
      viewMatrix[0][1] = up.x;
      viewMatrix[1][1] = up.y;
      viewMatrix[2][1] = up.z;
      viewMatrix[0][2] = forward.x;
      viewMatrix[1][2] = forward.y;
      viewMatrix[2][2] = forward.z;
      viewMatrix[3][0] = -glm::dot(right, position);
      viewMatrix[3][1] = -glm::dot(up, position);
      viewMatrix[3][2] = -glm::dot(forward, position);
    }
  } // namespace Core
} // namespace GameEngine