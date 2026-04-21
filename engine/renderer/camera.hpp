#pragma once

#include "../ecs/transform_system.hpp"
#include "../platform/input.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace GameEngine::Renderer
{

/**
 * @brief FPS-style camera controller.
 *
 * Provides:
 * - WASD movement (relative to camera facing)
 * - Mouse look (yaw/pitch)
 * - Shift to sprint, Space/Ctrl for up/down
 *
 * The camera uses its own transform in the TransformSystem,
 * following DOD principles.
 */
class Camera
{
  public:
    /**
     * @brief Creates a camera and registers it with the transform system.
     * @param transforms Reference to the transform system.
     * @param aspectRatio Screen width / height for projection.
     */
    Camera(ECS::TransformSystem& transforms, float aspectRatio);

    /**
     * @brief Updates camera based on input. Call once per frame.
     * @param input Reference to input system.
     * @param deltaTime Time since last frame in seconds.
     */
    void update(Platform::Input& input, float deltaTime);

    /**
     * @brief Gets the view matrix (inverse of camera world transform).
     */
    glm::mat4 getViewMatrix() const;

    /**
     * @brief Gets the projection matrix.
     */
    const glm::mat4& getProjectionMatrix() const { return m_projection; }

    /**
     * @brief Gets the combined view-projection matrix.
     */
    glm::mat4 getViewProjectionMatrix() const;

    /**
     * @brief Sets the camera position directly.
     */
    void setPosition(const glm::vec3& position);

    /**
     * @brief Gets the camera's world position.
     */
    glm::vec3 getPosition() const;

    /**
     * @brief Gets the camera's forward direction.
     */
    glm::vec3 getForward() const;

    /**
     * @brief Gets the camera's right direction.
     */
    glm::vec3 getRight() const;

    /**
     * @brief Gets the camera's up direction.
     */
    glm::vec3 getUp() const;

    /**
     * @brief Gets the transform ID for this camera.
     */
    ECS::TransformID getTransformID() const { return m_transformID; }

    // ===== SETTINGS =====

    float moveSpeed = 5.0f;       ///< Units per second
    float sprintMultiplier = 2.5f; ///< Speed multiplier when sprinting
    float mouseSensitivity = 0.002f; ///< Radians per pixel
    float fov = 45.0f;            ///< Field of view in degrees
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

  private:
    ECS::TransformSystem& m_transforms;
    ECS::TransformID m_transformID;

    glm::mat4 m_projection;
    float m_aspectRatio;

    // Euler angles (yaw = Y rotation, pitch = X rotation)
    float m_yaw = 0.0f;    // Rotation around Y axis (left/right)
    float m_pitch = 0.0f;  // Rotation around X axis (up/down)

    void updateProjection();
    void updateRotation();
};

} // namespace GameEngine::Renderer
