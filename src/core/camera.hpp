#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace GameEngine
{
  namespace Core
  {
    class Camera
    {
    public:
      Camera();
      ~Camera() = default;

      // Set camera matrices
      void setPerspectiveProjection(float fovy, float aspect, float near, float far);
      void setOrthographicProjection(float left, float right, float bottom, float top, float near, float far);

      // Camera movement and rotation
      void setViewDirection(glm::vec3 position, glm::vec3 direction, glm::vec3 up = glm::vec3{0.f, -1.f, 0.f});
      void setViewTarget(glm::vec3 position, glm::vec3 target, glm::vec3 up = glm::vec3{0.f, -1.f, 0.f});
      void setViewYXZ(glm::vec3 position, glm::vec3 rotation);

      // Getters
      const glm::mat4& getProjection() const { return projectionMatrix; }
      const glm::mat4& getView() const { return viewMatrix; }
      glm::vec3 getPosition() const { return position; }
      glm::vec3 getRotation() const { return rotation; }

      // Movement controls
      void moveForward(float amount);
      void moveRight(float amount);
      void moveUp(float amount);
      void rotate(glm::vec3 deltaRotation);

      // Update position and rotation directly
      void setPosition(glm::vec3 newPosition) { position = newPosition; updateViewMatrix(); }
      void setRotation(glm::vec3 newRotation) { rotation = newRotation; updateViewMatrix(); }

    private:
      void updateViewMatrix();

      glm::mat4 projectionMatrix{1.f};
      glm::mat4 viewMatrix{1.f};
      
      // Camera state
      glm::vec3 position{0.f, 0.f, -2.5f};
      glm::vec3 rotation{0.f, 0.f, 0.f}; // Euler angles: pitch, yaw, roll
      
      // Camera vectors
      glm::vec3 forward{0.f, 0.f, 1.f};
      glm::vec3 right{1.f, 0.f, 0.f};
      glm::vec3 up{0.f, -1.f, 0.f};
    };
  } // namespace Core
} // namespace GameEngine