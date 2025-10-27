/**
 * @file player_camera_controller.cpp
 * @brief Implementation of player-following camera
 */

#include "player_camera_controller.hpp"
#include "../../input/input_manager.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace WildCore_Engine
{
  namespace Core
  {
    PlayerCameraController::PlayerCameraController()
    {
      position = glm::vec3(0.0f, 5.0f, 12.0f);  // Behind and above the cube grid
      rotation = glm::vec3(-15.0f, 0.0f, 0.0f); // Looking down at cubes
      setViewMode(ViewMode::THIRD_PERSON_MEDIUM);
    }
    
    void PlayerCameraController::update(float deltaTime, GameEngine::Input::InputManager* input)
    {
      if (!input) return;
      
      // Get target entity position (would normally query from ECS)
      // For now, using a placeholder
      glm::vec3 entityPos = targetPosition; // TODO: Get from ECS world
      
      // Handle view mode switching
      if (input->isKeyPressed(GLFW_KEY_V))
      {
        cycleViewMode();
      }
      
      // Process mouse input for rotation
      processMouseInput(input);
      
      // Update camera based on current mode
      if (currentMode == ViewMode::FIRST_PERSON)
      {
        updateFirstPerson(deltaTime, entityPos);
      }
      else
      {
        updateThirdPerson(deltaTime, entityPos);
      }
      
      // Apply camera effects
      if (shakeIntensity > 0.0f)
      {
        position = applyCameraShake(position, deltaTime);
      }
      
      if (headBobEnabled && currentMode == ViewMode::FIRST_PERSON)
      {
        position = applyHeadBob(position, deltaTime);
      }
    }
    
    void PlayerCameraController::updateFirstPerson(float deltaTime, const glm::vec3& entityPos)
    {
      // Position camera at entity position + eye height
      glm::vec3 targetPos = entityPos + glm::vec3(0.0f, eyeHeight, 0.0f);
      
      // Smooth movement
      position = glm::mix(position, targetPos, followSpeed * deltaTime);
    }
    
    void PlayerCameraController::updateThirdPerson(float deltaTime, const glm::vec3& entityPos)
    {
      // Get current config based on view mode
      int configIndex = static_cast<int>(currentMode) - 1; // Skip first person
      TPSConfig& config = tpsConfigs[configIndex];
      
      // Calculate desired camera position
      glm::vec3 forward = calculateForward();
      glm::vec3 right = calculateRight(forward);
      
      // Offset from target
      glm::vec3 offset{0.0f};
      offset -= forward * config.distance;  // Behind
      offset.y += config.height;            // Above
      offset += right * config.lateralOffset; // Side offset if any
      
      glm::vec3 desiredPos = entityPos + offset;
      
      // Check for collision
      if (collisionEnabled)
      {
        float collisionDist = checkCollision(entityPos, desiredPos);
        if (collisionDist < config.distance)
        {
          // Move camera closer if collision detected
          offset = glm::normalize(offset) * collisionDist * 0.9f; // 0.9 to avoid clipping
          desiredPos = entityPos + offset;
        }
      }
      
      // Smooth camera movement
      smoothedPosition = glm::mix(smoothedPosition, desiredPos, followSpeed * deltaTime);
      position = smoothedPosition;
      
      // Look at target
      glm::vec3 lookTarget = entityPos + glm::vec3(0.0f, 1.0f, 0.0f); // Look slightly above center
      glm::vec3 toTarget = glm::normalize(lookTarget - position);
      
      // Convert to euler angles for smooth rotation
      float targetPitch = glm::degrees(asin(-toTarget.y));
      float targetYaw = glm::degrees(atan2(toTarget.z, toTarget.x));
      
      // Smooth rotation
      rotation.x = glm::mix(rotation.x, targetPitch, rotationSpeed * deltaTime);
      rotation.y = glm::mix(rotation.y, targetYaw, rotationSpeed * deltaTime);
    }
    
    void PlayerCameraController::processMouseInput(GameEngine::Input::InputManager* input)
    {
      auto mousePos = input->getMousePosition();
      
      if (firstMouse)
      {
        lastMouseX = mousePos.x;
        lastMouseY = mousePos.y;
        firstMouse = false;
        return;
      }
      
      // Process mouse look (especially for first person or when holding right mouse in third)
      bool shouldProcessMouse = (currentMode == ViewMode::FIRST_PERSON) || 
                               input->isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
      
      if (shouldProcessMouse)
      {
        double xOffset = mousePos.x - lastMouseX;
        double yOffset = lastMouseY - mousePos.y;
        
        xOffset *= mouseSensitivity;
        yOffset *= mouseSensitivity;
        
        rotation.y += static_cast<float>(xOffset);
        rotation.x += static_cast<float>(yOffset);
        
        // Clamp pitch
        rotation.x = std::clamp(rotation.x, -80.0f, 80.0f);
        
        // Wrap yaw
        if (rotation.y > 360.0f) rotation.y -= 360.0f;
        if (rotation.y < 0.0f) rotation.y += 360.0f;
      }
      
      lastMouseX = mousePos.x;
      lastMouseY = mousePos.y;
    }
    
    float PlayerCameraController::checkCollision(const glm::vec3& from, const glm::vec3& to)
    {
      // TODO: Implement actual collision detection with world geometry
      // For now, return full distance (no collision)
      return glm::length(to - from);
    }
    
    glm::vec3 PlayerCameraController::applyCameraShake(const glm::vec3& pos, float deltaTime)
    {
      shakeTimer += deltaTime;
      shakeDuration -= deltaTime;
      
      if (shakeDuration <= 0.0f)
      {
        shakeIntensity = 0.0f;
        return pos;
      }
      
      // Generate shake offset using sin waves at different frequencies
      float shakeX = sin(shakeTimer * 35.0f) * shakeIntensity;
      float shakeY = sin(shakeTimer * 42.0f) * shakeIntensity;
      float shakeZ = sin(shakeTimer * 38.0f) * shakeIntensity * 0.5f;
      
      // Fade out shake over time
      float fadeOut = shakeDuration / 1.0f; // Assume max 1 second shake
      glm::vec3 shakeOffset(shakeX, shakeY, shakeZ);
      shakeOffset *= fadeOut;
      
      return pos + shakeOffset;
    }
    
    glm::vec3 PlayerCameraController::applyHeadBob(const glm::vec3& pos, float deltaTime)
    {
      headBobTimer += deltaTime;
      
      // Simple sine wave for vertical bob
      float bobOffset = sin(headBobTimer * headBobFrequency) * headBobAmplitude;
      
      // Slight horizontal figure-8 motion
      float bobX = sin(headBobTimer * headBobFrequency * 0.5f) * headBobAmplitude * 0.3f;
      
      return pos + glm::vec3(bobX, bobOffset, 0.0f);
    }
    
    void PlayerCameraController::setViewMode(ViewMode mode)
    {
      currentMode = mode;
      
      // Update desired distance based on mode
      if (mode != ViewMode::FIRST_PERSON)
      {
        int configIndex = static_cast<int>(mode) - 1;
        desiredDistance = tpsConfigs[configIndex].distance;
      }
    }
    
    void PlayerCameraController::cycleViewMode()
    {
      int nextMode = (static_cast<int>(currentMode) + 1) % 4;
      setViewMode(static_cast<ViewMode>(nextMode));
    }
    
    void PlayerCameraController::addCameraShake(float intensity, float duration)
    {
      shakeIntensity = intensity;
      shakeDuration = duration;
      shakeTimer = 0.0f;
    }
    
    void PlayerCameraController::applyToView(Rendering::View& view)
    {
      glm::vec3 forward = calculateForward();
      glm::vec3 right = calculateRight(forward);
      glm::vec3 up = calculateUp(forward, right);
      
      view.position = position;
      view.forward = forward;
      view.up = up;
      view.right = right;
      
      view.updateViewMatrix();
    }
    
    void PlayerCameraController::reset()
    {
      position = glm::vec3(0.0f, 2.0f, 5.0f);
      rotation = glm::vec3(-10.0f, 0.0f, 0.0f);
      smoothedPosition = position;
      shakeIntensity = 0.0f;
      headBobTimer = 0.0f;
      firstMouse = true;
      setViewMode(ViewMode::THIRD_PERSON_MEDIUM);
    }
    
  } // namespace Core
} // namespace WildCore_Engine