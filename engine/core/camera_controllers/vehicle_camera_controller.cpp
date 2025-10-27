/**
 * @file vehicle_camera_controller.cpp
 * @brief Implementation of vehicle chase camera
 */

#include "vehicle_camera_controller.hpp"
#include "../../input/input_manager.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace WildCore_Engine
{
  namespace Core
  {
    VehicleCameraController::VehicleCameraController()
    {
      position = glm::vec3(0.0f, 8.0f, -15.0f);  // Behind and above for chase view
      rotation = glm::vec3(-20.0f, 0.0f, 0.0f);  // Looking down at cubes
      actualPosition = position;
      setViewMode(ViewMode::CHASE_MEDIUM);
    }
    
    void VehicleCameraController::update(float deltaTime, GameEngine::Input::InputManager* input)
    {
      if (!input) return;
      
      // Handle view mode switching
      if (input->isKeyPressed(GLFW_KEY_C))
      {
        cycleViewMode();
      }
      
      // Handle look back
      lookingBack = input->isKeyPressed(GLFW_KEY_B);
      
      // Update based on current view mode
      switch (currentMode)
      {
        case ViewMode::CHASE_CLOSE:
        case ViewMode::CHASE_MEDIUM:
        case ViewMode::CHASE_FAR:
          updateChaseCamera(deltaTime);
          break;
          
        case ViewMode::HOOD:
        case ViewMode::BUMPER:
        case ViewMode::COCKPIT:
          updateFixedCamera(deltaTime);
          break;
          
        case ViewMode::CINEMATIC:
          updateCinematicCamera(deltaTime);
          break;
      }
    }
    
    void VehicleCameraController::updateChaseCamera(float deltaTime)
    {
      // Get config for current chase mode
      int configIndex = static_cast<int>(currentMode);
      ChaseConfig& config = chaseConfigs[configIndex];
      
      // Calculate ideal camera position
      glm::vec3 offset = -vehicleForward * config.distance;
      offset.y = config.height;
      
      // Apply look-ahead based on velocity
      if (glm::length(vehicleVelocity) > 0.1f)
      {
        lookAheadOffset = glm::mix(
          lookAheadOffset,
          glm::normalize(vehicleVelocity) * lookAheadDistance,
          lookAheadSpeed * deltaTime
        );
      }
      
      // Apply drift camera rotation if enabled
      if (driftCameraEnabled)
      {
        driftAngle = calculateDriftAngle();
        float rotationRad = glm::radians(driftAngle);
        glm::mat3 rotMatrix = glm::mat3(
          cos(rotationRad), 0, sin(rotationRad),
          0, 1, 0,
          -sin(rotationRad), 0, cos(rotationRad)
        );
        offset = rotMatrix * offset;
      }
      
      // Handle look back
      if (lookingBack)
      {
        offset = vehicleForward * config.distance;  // Flip to front
        offset.y = config.height;
      }
      
      idealPosition = vehiclePosition + offset;
      
      // Apply spring physics for smooth following
      applySpringPhysics(deltaTime);
      
      position = actualPosition;
      
      // Look at vehicle with look-ahead
      glm::vec3 lookTarget = vehiclePosition + lookAheadOffset;
      lookTarget.y += config.lookAtHeight;
      
      // Smooth look-at
      smoothedLookAt = glm::mix(smoothedLookAt, lookTarget, rotationSmoothSpeed * deltaTime);
      
      // Calculate rotation from look direction
      glm::vec3 toTarget = glm::normalize(smoothedLookAt - position);
      rotation.x = glm::degrees(asin(-toTarget.y));
      rotation.y = glm::degrees(atan2(toTarget.z, toTarget.x)) - 90.0f;
      
      // Update FOV
      fov = config.fov;
    }
    
    void VehicleCameraController::updateFixedCamera(float deltaTime)
    {
      glm::vec3 offset;
      
      switch (currentMode)
      {
        case ViewMode::HOOD:
          offset = hoodOffset;
          fov = 65.0f;
          break;
        case ViewMode::BUMPER:
          offset = bumperOffset;
          fov = 70.0f;
          break;
        case ViewMode::COCKPIT:
          offset = cockpitOffset;
          fov = 55.0f;
          break;
        default:
          break;
      }
      
      // Transform offset by vehicle orientation
      // For now, simplified - would normally use vehicle's rotation matrix
      position = vehiclePosition + offset;
      
      // Look forward along vehicle direction
      glm::vec3 lookTarget = position + vehicleForward * 10.0f;
      
      // Add slight look-ahead based on velocity
      if (glm::length(vehicleVelocity) > 0.1f)
      {
        lookTarget += glm::normalize(vehicleVelocity) * 2.0f;
      }
      
      glm::vec3 toTarget = glm::normalize(lookTarget - position);
      rotation.x = glm::degrees(asin(-toTarget.y));
      rotation.y = glm::degrees(atan2(toTarget.z, toTarget.x)) - 90.0f;
    }
    
    void VehicleCameraController::updateCinematicCamera(float deltaTime)
    {
      cinematicTimer += deltaTime;
      
      // Change shot every few seconds
      if (cinematicTimer > 4.0f)
      {
        cinematicTimer = 0.0f;
        cinematicShotIndex = (cinematicShotIndex + 1) % 5;
      }
      
      // Different cinematic shots
      switch (cinematicShotIndex)
      {
        case 0: // Sweeping side view
        {
          float angle = cinematicTimer * 0.5f;
          float radius = 15.0f;
          position.x = vehiclePosition.x + cos(angle) * radius;
          position.y = vehiclePosition.y + 3.0f;
          position.z = vehiclePosition.z + sin(angle) * radius;
          break;
        }
        case 1: // Low angle front
        {
          position = vehiclePosition + vehicleForward * 10.0f;
          position.y = 0.5f;
          break;
        }
        case 2: // High overhead
        {
          position = vehiclePosition + glm::vec3(0.0f, 20.0f, -5.0f);
          break;
        }
        case 3: // Tracking shot from side
        {
          position = vehiclePosition + glm::vec3(10.0f, 2.0f, 0.0f);
          break;
        }
        case 4: // Dynamic chase
        {
          float dynamicDist = 8.0f + sin(cinematicTimer) * 3.0f;
          position = vehiclePosition - vehicleForward * dynamicDist;
          position.y += 2.0f + cos(cinematicTimer * 2.0f);
          break;
        }
      }
      
      // Always look at vehicle
      glm::vec3 toTarget = glm::normalize(vehiclePosition - position);
      rotation.x = glm::degrees(asin(-toTarget.y));
      rotation.y = glm::degrees(atan2(toTarget.z, toTarget.x)) - 90.0f;
      
      fov = 50.0f + sin(cinematicTimer * 0.3f) * 10.0f; // Slight FOV breathing
    }
    
    void VehicleCameraController::applySpringPhysics(float deltaTime)
    {
      // Calculate spring force
      glm::vec3 displacement = idealPosition - actualPosition;
      glm::vec3 springForce = displacement * springStiffness;
      
      // Apply damping
      glm::vec3 dampingForce = -springVelocity * springDamping;
      
      // Update velocity and position
      glm::vec3 acceleration = springForce + dampingForce;
      springVelocity += acceleration * deltaTime;
      actualPosition += springVelocity * deltaTime;
      
      // Clamp velocity to prevent instability
      float maxVelocity = 50.0f;
      if (glm::length(springVelocity) > maxVelocity)
      {
        springVelocity = glm::normalize(springVelocity) * maxVelocity;
      }
    }
    
    float VehicleCameraController::calculateDriftAngle()
    {
      // Calculate drift based on lateral velocity vs forward direction
      if (glm::length(vehicleVelocity) < 0.1f)
        return 0.0f;
      
      glm::vec3 velocityDir = glm::normalize(vehicleVelocity);
      float dot = glm::dot(velocityDir, vehicleForward);
      float angle = acos(glm::clamp(dot, -1.0f, 1.0f));
      
      // Determine direction of drift
      glm::vec3 cross = glm::cross(vehicleForward, velocityDir);
      float sign = (cross.y > 0) ? 1.0f : -1.0f;
      
      return glm::clamp(glm::degrees(angle) * sign, -maxDriftAngle, maxDriftAngle);
    }
    
    void VehicleCameraController::setViewMode(ViewMode mode)
    {
      currentMode = mode;
      
      // Reset spring physics when changing modes
      if (mode == ViewMode::CHASE_CLOSE || 
          mode == ViewMode::CHASE_MEDIUM || 
          mode == ViewMode::CHASE_FAR)
      {
        springVelocity = glm::vec3(0.0f);
        actualPosition = getIdealPosition();
      }
      
      // Reset cinematic timer
      if (mode == ViewMode::CINEMATIC)
      {
        cinematicTimer = 0.0f;
        cinematicShotIndex = 0;
      }
    }
    
    void VehicleCameraController::cycleViewMode()
    {
      int nextMode = (static_cast<int>(currentMode) + 1) % 7;
      setViewMode(static_cast<ViewMode>(nextMode));
    }
    
    glm::vec3 VehicleCameraController::getIdealPosition()
    {
      if (currentMode < ViewMode::HOOD)
      {
        int configIndex = static_cast<int>(currentMode);
        ChaseConfig& config = chaseConfigs[configIndex];
        glm::vec3 offset = -vehicleForward * config.distance;
        offset.y = config.height;
        return vehiclePosition + offset;
      }
      return position;
    }
    
    void VehicleCameraController::applyToView(Rendering::View& view)
    {
      glm::vec3 forward = calculateForward();
      glm::vec3 right = calculateRight(forward);
      glm::vec3 up = calculateUp(forward, right);
      
      view.position = position;
      view.forward = forward;
      view.up = up;
      view.right = right;
      view.fov = fov;
      
      view.updateViewMatrix();
    }
    
    void VehicleCameraController::reset()
    {
      position = glm::vec3(0.0f, 3.0f, -8.0f);
      rotation = glm::vec3(-15.0f, 0.0f, 0.0f);
      actualPosition = position;
      springVelocity = glm::vec3(0.0f);
      lookAheadOffset = glm::vec3(0.0f);
      driftAngle = 0.0f;
      smoothedLookAt = glm::vec3(0.0f);
      cinematicTimer = 0.0f;
      setViewMode(ViewMode::CHASE_MEDIUM);
    }
    
  } // namespace Core
} // namespace WildCore_Engine