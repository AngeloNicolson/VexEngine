/**
 * @file free_cam_controller.hpp
 * @brief Free-roaming debug camera controller
 */

#pragma once

#include "../camera_controller.hpp"
#include <GLFW/glfw3.h>

namespace WildCore_Engine
{
  namespace Core
  {
    /**
     * @class FreeCamController
     * @brief Debug camera with free movement and noclip
     * 
     * Provides WASD movement and mouse look for debugging and level exploration.
     * Similar to spectator mode in games or editor cameras.
     */
    class FreeCamController : public CameraController
    {
    public:
      FreeCamController();
      ~FreeCamController() override = default;
      
      // CameraController interface
      void update(float deltaTime, GameEngine::Input::InputManager* input) override;
      void applyToView(Rendering::View& view) override;
      glm::vec3 getPosition() const override { return position; }
      glm::vec3 getForward() const override { return calculateForward(); }
      void reset() override;
      const char* getTypeName() const override { return "FreeCam"; }
      
      // FreeCam specific settings
      void setMovementSpeed(float speed) { movementSpeed = speed; }
      void setMouseSensitivity(float sensitivity) { mouseSensitivity = sensitivity; }
      void setSprintMultiplier(float multiplier) { sprintMultiplier = multiplier; }
      
      // Movement state
      void setPosition(const glm::vec3& pos) { position = pos; }
      void setRotation(const glm::vec3& rot) { rotation = rot; }
      
    private:
      // Movement settings
      float movementSpeed = 10.0f;      // Units per second
      float mouseSensitivity = 0.1f;    // Degrees per pixel
      float sprintMultiplier = 3.0f;    // Speed multiplier when sprinting
      float smoothing = 10.0f;          // Movement smoothing factor
      
      // Mouse state
      bool firstMouse = true;
      double lastMouseX = 0.0;
      double lastMouseY = 0.0;
      
      // Velocity for smooth movement
      glm::vec3 velocity{0.0f};
      
      /**
       * @brief Process keyboard input for movement
       */
      void processKeyboard(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Process mouse input for looking
       */
      void processMouse(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Clamp pitch rotation to prevent flipping
       */
      void clampPitch();
    };
    
  } // namespace Core
} // namespace WildCore_Engine