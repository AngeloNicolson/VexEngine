#include "camera.hpp"

#include <algorithm>
#include <cmath>

namespace GameEngine::Renderer
{

Camera::Camera(ECS::TransformSystem& transforms, float aspectRatio)
    : m_transforms(transforms)
    , m_aspectRatio(aspectRatio)
{
    // Create camera transform in the system
    m_transformID = m_transforms.createNamed("camera");
    m_transforms.setPosition(m_transformID, glm::vec3(0.0f, 0.0f, 5.0f));

    updateProjection();
    updateRotation();
}

void Camera::update(Platform::Input& input, float deltaTime)
{
    // ===== MOUSE LOOK =====
    if (input.isMouseCaptured())
    {
        glm::vec2 delta = input.getMouseDelta();

        m_yaw += delta.x * mouseSensitivity;  // Fixed: was inverted
        m_pitch -= delta.y * mouseSensitivity;

        // Clamp pitch to avoid gimbal lock
        const float maxPitch = glm::radians(89.0f);
        m_pitch = std::clamp(m_pitch, -maxPitch, maxPitch);

        updateRotation();
    }

    // ===== KEYBOARD MOVEMENT =====
    glm::vec3 moveDir(0.0f);

    // Get camera's local axes
    glm::vec3 forward = getForward();
    glm::vec3 right = getRight();
    glm::vec3 up(0.0f, 1.0f, 0.0f); // World up for vertical movement

    // WASD - horizontal movement relative to camera facing
    if (input.isKeyDown(Platform::Key::W))
    {
        moveDir += forward;
    }
    if (input.isKeyDown(Platform::Key::S))
    {
        moveDir -= forward;
    }
    if (input.isKeyDown(Platform::Key::D))
    {
        moveDir += right;
    }
    if (input.isKeyDown(Platform::Key::A))
    {
        moveDir -= right;
    }

    // Space/Ctrl - vertical movement
    if (input.isKeyDown(Platform::Key::Space))
    {
        moveDir += up;
    }
    if (input.isKeyDown(Platform::Key::LeftControl))
    {
        moveDir -= up;
    }

    // Normalize if moving diagonally
    if (glm::length(moveDir) > 0.0f)
    {
        moveDir = glm::normalize(moveDir);
    }

    // Apply speed
    float speed = moveSpeed;
    if (input.isKeyDown(Platform::Key::LeftShift))
    {
        speed *= sprintMultiplier;
    }

    // Update position
    glm::vec3 position = getPosition();
    position += moveDir * speed * deltaTime;
    m_transforms.setPosition(m_transformID, position);

    // ===== TOGGLE MOUSE CAPTURE =====
    if (input.isKeyPressed(Platform::Key::Escape))
    {
        input.toggleMouseCapture();
    }
}

glm::mat4 Camera::getViewMatrix() const
{
    // View matrix is inverse of camera's world transform
    // For FPS camera, we build it directly from position and orientation
    glm::vec3 position = getPosition();
    glm::vec3 forward = getForward();
    glm::vec3 up = getUp();

    return glm::lookAt(position, position + forward, up);
}

glm::mat4 Camera::getViewProjectionMatrix() const
{
    return m_projection * getViewMatrix();
}

void Camera::setPosition(const glm::vec3& position)
{
    m_transforms.setPosition(m_transformID, position);
}

glm::vec3 Camera::getPosition() const
{
    return m_transforms.getPosition(m_transformID);
}

glm::vec3 Camera::getForward() const
{
    // Forward direction from yaw and pitch
    float cosP = std::cos(m_pitch);
    return glm::vec3(
        std::sin(m_yaw) * cosP,
        std::sin(m_pitch),
        -std::cos(m_yaw) * cosP
    );
}

glm::vec3 Camera::getRight() const
{
    // Right is perpendicular to forward and world up
    return glm::normalize(glm::cross(getForward(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 Camera::getUp() const
{
    // Up is perpendicular to right and forward
    return glm::normalize(glm::cross(getRight(), getForward()));
}

void Camera::updateProjection()
{
    m_projection = glm::perspective(
        glm::radians(fov),
        m_aspectRatio,
        nearPlane,
        farPlane
    );

    // Vulkan has Y flipped compared to OpenGL
    m_projection[1][1] *= -1;
}

void Camera::updateRotation()
{
    // Build quaternion from yaw/pitch for the transform system
    glm::quat yawQuat = glm::angleAxis(m_yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::quat pitchQuat = glm::angleAxis(m_pitch, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::quat rotation = yawQuat * pitchQuat;

    m_transforms.setRotation(m_transformID, rotation);
}

} // namespace GameEngine::Renderer
