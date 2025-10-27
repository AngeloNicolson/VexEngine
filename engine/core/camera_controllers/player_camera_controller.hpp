/**
 * @file player_camera_controller.hpp
 * @brief Camera controller for following player entities
 */

#pragma once

#include "../camera_controller.hpp"

namespace WildCore_Engine
{
  namespace Core
  {
    // Entity type for ECS (would normally come from ECS system)
    using Entity = uint32_t;
    /**
     * @class PlayerCameraController
     * @brief Third/First person camera that follows a player entity
     * 
     * Supports both first-person and third-person modes with smooth following,
     * collision detection, and various camera effects.
     */
    class PlayerCameraController : public CameraController
    {
    public:
      enum class ViewMode
      {
        FIRST_PERSON,
        THIRD_PERSON_CLOSE,
        THIRD_PERSON_MEDIUM,
        THIRD_PERSON_FAR
      };
      
      PlayerCameraController();
      ~PlayerCameraController() override = default;
      
      // CameraController interface
      void update(float deltaTime, GameEngine::Input::InputManager* input) override;
      void applyToView(Rendering::View& view) override;
      glm::vec3 getPosition() const override { return position; }
      glm::vec3 getForward() const override { return calculateForward(); }
      void reset() override;
      const char* getTypeName() const override { return "PlayerCamera"; }
      
      // Player-specific functions
      void setTarget(Entity entity) { targetEntity = entity; }
      void setViewMode(ViewMode mode);
      void cycleViewMode();
      
      // Camera settings
      void setFollowSpeed(float speed) { followSpeed = speed; }
      void setMouseSensitivity(float sensitivity) { mouseSensitivity = sensitivity; }
      void enableCollision(bool enable) { collisionEnabled = enable; }
      
      // Camera effects
      void addCameraShake(float intensity, float duration);
      void setHeadBob(bool enable) { headBobEnabled = enable; }
      
    private:
      // Target entity
      Entity targetEntity;
      glm::vec3 targetPosition{0.0f};
      
      // View mode settings
      ViewMode currentMode = ViewMode::THIRD_PERSON_MEDIUM;
      
      // Third person offsets for different modes
      struct TPSConfig
      {
        float distance;
        float height;
        float lateralOffset;
      };
      
      TPSConfig tpsConfigs[3] = {
        {3.0f, 1.5f, 0.0f},   // Close
        {5.0f, 2.0f, 0.0f},   // Medium
        {8.0f, 3.0f, 0.0f}    // Far
      };
      
      // First person settings
      float eyeHeight = 1.7f;  // Height above entity position
      
      // Movement settings
      float followSpeed = 10.0f;
      float rotationSpeed = 5.0f;
      float mouseSensitivity = 0.15f;
      
      // Camera state
      float currentDistance = 5.0f;
      float desiredDistance = 5.0f;
      glm::vec3 smoothedPosition{0.0f};
      
      // Collision
      bool collisionEnabled = true;
      float collisionRadius = 0.3f;
      
      // Camera effects
      float shakeIntensity = 0.0f;
      float shakeDuration = 0.0f;
      float shakeTimer = 0.0f;
      
      bool headBobEnabled = true;
      float headBobTimer = 0.0f;
      float headBobFrequency = 5.0f;
      float headBobAmplitude = 0.05f;
      
      // Mouse state
      bool firstMouse = true;
      double lastMouseX = 0.0;
      double lastMouseY = 0.0;
      
      /**
       * @brief Update camera for first person mode
       */
      void updateFirstPerson(float deltaTime, const glm::vec3& entityPos);
      
      /**
       * @brief Update camera for third person mode
       */
      void updateThirdPerson(float deltaTime, const glm::vec3& entityPos);
      
      /**
       * @brief Check for camera collision with world
       */
      float checkCollision(const glm::vec3& from, const glm::vec3& to);
      
      /**
       * @brief Apply camera shake effect
       */
      glm::vec3 applyCameraShake(const glm::vec3& pos, float deltaTime);
      
      /**
       * @brief Apply head bob effect
       */
      glm::vec3 applyHeadBob(const glm::vec3& pos, float deltaTime);
      
      /**
       * @brief Process mouse input for camera rotation
       */
      void processMouseInput(GameEngine::Input::InputManager* input);
    };
    
  } // namespace Core
} // namespace WildCore_Engine