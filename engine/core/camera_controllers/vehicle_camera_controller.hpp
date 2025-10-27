/**
 * @file vehicle_camera_controller.hpp
 * @brief Camera controller for vehicle gameplay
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
     * @class VehicleCameraController
     * @brief Chase camera optimized for vehicle gameplay
     * 
     * Features spring-arm physics, velocity-based look-ahead, and multiple view modes
     * similar to racing games and GTA-style vehicle cameras.
     */
    class VehicleCameraController : public CameraController
    {
    public:
      enum class ViewMode
      {
        CHASE_CLOSE,      // Close behind vehicle
        CHASE_MEDIUM,     // Medium distance
        CHASE_FAR,        // Far distance
        HOOD,            // On hood looking forward
        BUMPER,          // Front bumper view
        COCKPIT,         // Inside vehicle
        CINEMATIC        // Dynamic cinematic angles
      };
      
      VehicleCameraController();
      ~VehicleCameraController() override = default;
      
      // CameraController interface
      void update(float deltaTime, GameEngine::Input::InputManager* input) override;
      void applyToView(Rendering::View& view) override;
      glm::vec3 getPosition() const override { return position; }
      glm::vec3 getForward() const override { return calculateForward(); }
      void reset() override;
      const char* getTypeName() const override { return "VehicleCamera"; }
      
      // Vehicle-specific functions
      void setTarget(Entity vehicle) { vehicleEntity = vehicle; }
      void setVehicleVelocity(const glm::vec3& vel) { vehicleVelocity = vel; }
      void setVehicleForward(const glm::vec3& fwd) { vehicleForward = fwd; }
      void setViewMode(ViewMode mode);
      void cycleViewMode();
      
      // Camera settings
      void setSpringStiffness(float stiffness) { springStiffness = stiffness; }
      void setSpringDamping(float damping) { springDamping = damping; }
      void setLookAheadDistance(float distance) { lookAheadDistance = distance; }
      void enableDriftCamera(bool enable) { driftCameraEnabled = enable; }
      
      // Special actions
      void lookBack(); // Temporary look back
      void resetCamera(); // Snap back to default position
      
    private:
      // Target vehicle
      Entity vehicleEntity;
      glm::vec3 vehiclePosition{0.0f};
      glm::vec3 vehicleVelocity{0.0f};
      glm::vec3 vehicleForward{0.0f, 0.0f, 1.0f};
      glm::vec3 vehicleUp{0.0f, 1.0f, 0.0f};
      
      // View mode
      ViewMode currentMode = ViewMode::CHASE_MEDIUM;
      
      // Chase camera configurations
      struct ChaseConfig
      {
        float distance;      // Distance behind vehicle
        float height;        // Height above vehicle
        float lookAtHeight;  // Height of look-at point on vehicle
        float fov;          // Field of view
      };
      
      ChaseConfig chaseConfigs[3] = {
        {4.0f, 1.5f, 0.8f, 60.0f},   // Close
        {7.0f, 2.5f, 1.0f, 55.0f},   // Medium
        {12.0f, 4.0f, 1.2f, 50.0f}   // Far
      };
      
      // Fixed camera positions (relative to vehicle)
      glm::vec3 hoodOffset{0.0f, 0.8f, 0.5f};
      glm::vec3 bumperOffset{0.0f, 0.5f, 2.0f};
      glm::vec3 cockpitOffset{0.0f, 1.2f, -0.3f};
      
      // Spring arm physics
      float springStiffness = 8.0f;
      float springDamping = 4.0f;
      glm::vec3 springVelocity{0.0f};
      glm::vec3 idealPosition{0.0f};
      glm::vec3 actualPosition{0.0f};
      
      // Look-ahead based on velocity
      float lookAheadDistance = 5.0f;
      float lookAheadSpeed = 2.0f;
      glm::vec3 lookAheadOffset{0.0f};
      
      // Drift camera (looks more to the side during drifts)
      bool driftCameraEnabled = true;
      float driftAngle = 0.0f;
      float maxDriftAngle = 30.0f;
      
      // Look back
      bool lookingBack = false;
      float lookBackTimer = 0.0f;
      
      // Cinematic mode
      float cinematicTimer = 0.0f;
      int cinematicShotIndex = 0;
      
      // Smooth rotation
      glm::vec3 smoothedLookAt{0.0f};
      float rotationSmoothSpeed = 5.0f;
      
      /**
       * @brief Update chase camera with spring physics
       */
      void updateChaseCamera(float deltaTime);
      
      /**
       * @brief Update fixed position cameras (hood, bumper, cockpit)
       */
      void updateFixedCamera(float deltaTime);
      
      /**
       * @brief Update cinematic camera with dynamic shots
       */
      void updateCinematicCamera(float deltaTime);
      
      /**
       * @brief Apply spring physics to camera position
       */
      void applySpringPhysics(float deltaTime);
      
      /**
       * @brief Calculate look-ahead offset based on velocity
       */
      glm::vec3 calculateLookAhead();
      
      /**
       * @brief Calculate drift camera offset
       */
      float calculateDriftAngle();
      
      /**
       * @brief Get ideal camera position for current mode
       */
      glm::vec3 getIdealPosition();
    };
    
  } // namespace Core
} // namespace WildCore_Engine