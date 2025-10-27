/**
 * @file camera_controller.hpp
 * @brief Base interface for camera controllers
 */

#pragma once

#include <glm/glm.hpp>
#include "../rendering/view.hpp"

// Forward declarations
namespace GameEngine {
  namespace Input { class InputManager; }
}

namespace WildCore_Engine
{
  
  namespace Core
  {
    class World;
    
    /**
     * @class CameraController
     * @brief Abstract base class for all camera controllers
     * 
     * Camera controllers define the behavior and movement logic for cameras.
     * Different controller types (free cam, player, vehicle) inherit from this.
     */
    class CameraController
    {
    public:
      virtual ~CameraController() = default;
      
      /**
       * @brief Update the camera controller
       * @param deltaTime Time elapsed since last update
       * @param input Input manager for handling user input
       */
      virtual void update(float deltaTime, GameEngine::Input::InputManager* input) = 0;
      
      /**
       * @brief Apply this controller's state to a view
       * @param view The view to update with camera data
       */
      virtual void applyToView(Rendering::View& view) = 0;
      
      /**
       * @brief Get the controller's position in world space
       */
      virtual glm::vec3 getPosition() const = 0;
      
      /**
       * @brief Get the controller's forward direction
       */
      virtual glm::vec3 getForward() const = 0;
      
      /**
       * @brief Reset the controller to its default state
       */
      virtual void reset() = 0;
      
      /**
       * @brief Handle controller activation
       */
      virtual void onActivate() {}
      
      /**
       * @brief Handle controller deactivation
       */
      virtual void onDeactivate() {}
      
      /**
       * @brief Get controller type name for debugging
       */
      virtual const char* getTypeName() const = 0;
      
    protected:
      // Common camera parameters
      glm::vec3 position{0.0f, 0.0f, 0.0f};
      glm::vec3 rotation{0.0f, 0.0f, 0.0f}; // Euler angles: pitch, yaw, roll
      
      // View parameters
      float fov = 45.0f;
      float nearPlane = 0.1f;
      float farPlane = 1000.0f;
      
      /**
       * @brief Calculate forward vector from rotation
       */
      glm::vec3 calculateForward() const
      {
        glm::vec3 forward;
        forward.x = cos(glm::radians(rotation.y)) * cos(glm::radians(rotation.x));
        forward.y = sin(glm::radians(rotation.x));
        forward.z = sin(glm::radians(rotation.y)) * cos(glm::radians(rotation.x));
        return glm::normalize(forward);
      }
      
      /**
       * @brief Calculate right vector from forward and up
       */
      glm::vec3 calculateRight(const glm::vec3& forward) const
      {
        return glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
      }
      
      /**
       * @brief Calculate up vector from right and forward
       */
      glm::vec3 calculateUp(const glm::vec3& forward, const glm::vec3& right) const
      {
        return glm::normalize(glm::cross(right, forward));
      }
    };
    
    /**
     * @enum CameraMode
     * @brief Types of camera controllers available
     */
    enum class CameraMode
    {
      ENGINE,     // Default engine camera (startup/menus)
      FREE_ROAM,  // Debug free-fly camera
      PLAYER,     // Player-attached camera (first/third person)
      VEHICLE,    // Vehicle-attached camera
      CINEMATIC   // Scripted/animated camera
    };
    
  } // namespace Core
} // namespace WildCore_Engine