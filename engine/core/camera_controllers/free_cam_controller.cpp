/**
 * @file free_cam_controller.cpp
 * @brief Implementation of free-roaming debug camera
 */

#include "free_cam_controller.hpp"
#include "../../input/input_manager.hpp"
#include <algorithm>

namespace WildCore_Engine
{
  namespace Core
  {
    FreeCamController::FreeCamController()
    {
      // Start closer to the cube grid for better viewing
      position = glm::vec3(5.0f, 5.0f, 15.0f);
      // Look towards the center of the cube grid
      rotation = glm::vec3(-10.0f, -15.0f, 0.0f); // Slight downward angle
    }
    
    void FreeCamController::update(float deltaTime, GameEngine::Input::InputManager* input)
    {
      if (!input) return;
      
      processKeyboard(deltaTime, input);
      processMouse(deltaTime, input);
      
      // Apply velocity with damping for smooth stop
      position += velocity * deltaTime;
      velocity *= (1.0f - smoothing * deltaTime); // Damping
      
      clampPitch();
    }
    
    void FreeCamController::processKeyboard(float deltaTime, GameEngine::Input::InputManager* input)
    {
      float speed = movementSpeed;
      
      // Sprint modifier
      if (input->isKeyPressed(GLFW_KEY_LEFT_SHIFT))
      {
        speed *= sprintMultiplier;
      }
      
      glm::vec3 forward = calculateForward();
      glm::vec3 right = calculateRight(forward);
      glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f); // World up for vertical movement
      
      glm::vec3 moveDirection{0.0f};
      
      // Forward/Backward
      if (input->isKeyPressed(GLFW_KEY_W))
        moveDirection += forward;
      if (input->isKeyPressed(GLFW_KEY_S))
        moveDirection -= forward;
      
      // Left/Right
      if (input->isKeyPressed(GLFW_KEY_A))
        moveDirection += right;
      if (input->isKeyPressed(GLFW_KEY_D))
        moveDirection -= right;
      
      // Up/Down (space/ctrl for vertical movement)
      if (input->isKeyPressed(GLFW_KEY_SPACE))
        moveDirection += up;
      if (input->isKeyPressed(GLFW_KEY_LEFT_CONTROL))
        moveDirection -= up;
      
      // Normalize diagonal movement
      if (glm::length(moveDirection) > 0.0f)
      {
        moveDirection = glm::normalize(moveDirection);
        velocity = moveDirection * speed;
      }
    }
    
    void FreeCamController::processMouse(float deltaTime, GameEngine::Input::InputManager* input)
    {
      auto mousePos = input->getMousePosition();
      
      if (firstMouse)
      {
        lastMouseX = mousePos.x;
        lastMouseY = mousePos.y;
        firstMouse = false;
        return;
      }
      
      // Only process mouse look when right mouse button is held (common in editors)
      if (input->isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT))
      {
        double xOffset = lastMouseX - mousePos.x;
        double yOffset = lastMouseY - mousePos.y;
        
        xOffset *= mouseSensitivity;
        yOffset *= mouseSensitivity;
        
        rotation.y += static_cast<float>(xOffset); // Yaw
        rotation.x += static_cast<float>(yOffset); // Pitch
        
        // Wrap yaw to [0, 360]
        if (rotation.y > 360.0f)
          rotation.y -= 360.0f;
        if (rotation.y < 0.0f)
          rotation.y += 360.0f;
      }
      
      lastMouseX = mousePos.x;
      lastMouseY = mousePos.y;
    }
    
    void FreeCamController::clampPitch()
    {
      // Prevent camera from flipping
      rotation.x = std::clamp(rotation.x, -89.0f, 89.0f);
    }
    
    void FreeCamController::applyToView(Rendering::View& view)
    {
      // Calculate orientation vectors
      glm::vec3 forward = calculateForward();
      glm::vec3 right = calculateRight(forward);
      glm::vec3 up = calculateUp(forward, right);
      
      // Update view position and orientation
      view.position = position;
      view.forward = forward;
      view.up = up;
      view.right = right;
      
      // Update matrices
      view.updateViewMatrix();
      
      // Keep projection settings (they can be set elsewhere or use defaults)
      // The view already has its projection matrix set
    }
    
    void FreeCamController::reset()
    {
      position = glm::vec3(0.0f, 5.0f, 10.0f);
      rotation = glm::vec3(0.0f, 0.0f, 0.0f);
      velocity = glm::vec3(0.0f);
      firstMouse = true;
    }
    
  } // namespace Core
} // namespace WildCore_Engine
