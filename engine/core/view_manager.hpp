/**
 * @file view_manager.hpp
 * @brief Manages views and camera controllers for the engine
 */

#pragma once

#include "../rendering/view.hpp"
#include "camera_controller.hpp"
#include <memory>
#include <unordered_map>
#include <string>

// Forward declarations
namespace GameEngine {
  namespace Input { class InputManager; }
}

namespace WildCore_Engine
{
  namespace Core
  {
    
    /**
     * @class ViewManager
     * @brief Manages active view and camera controllers
     * 
     * Following Frostbite's architecture, this class manages the rendering view
     * and coordinates between different camera controllers.
     */
    class ViewManager
    {
    public:
      ViewManager();
      ~ViewManager();
      
      /**
       * @brief Initialize the view manager with default cameras
       */
      void initialize(float aspectRatio);
      
      /**
       * @brief Update active camera and view
       */
      void update(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Get the current view for rendering
       */
      Rendering::View& getActiveView() { return activeView; }
      const Rendering::View& getActiveView() const { return activeView; }
      
      /**
       * @brief Get the main camera view (for future debug visualization)
       * Currently returns active view
       */
      const Rendering::View& getMainView() const { return activeView; }
      
      /**
       * @brief Reserved for future debug camera support
       */
      const Rendering::View& getDebugView() const { return activeView; }
      
      /**
       * @brief Check if currently in debug camera mode
       * Reserved for future implementation
       */
      bool isInDebugMode() const { return false; }
      
      /**
       * @brief Register a camera controller
       */
      void registerController(CameraMode mode, std::unique_ptr<CameraController> controller);
      
      /**
       * @brief Switch to a different camera mode
       */
      void switchToCamera(CameraMode mode);
      
      /**
       * @brief Switch to debug observer camera
       * Currently disabled - reserved for future multi-camera support
       */
      void switchToDebugCamera();
      
      /**
       * @brief Get the current camera mode
       */
      CameraMode getCurrentMode() const { return currentMode; }
      
      /**
       * @brief Get active camera controller
       */
      CameraController* getActiveController() { return activeController; }
      
      /**
       * @brief Set view projection parameters
       */
      void setProjection(float fov, float aspectRatio, float nearPlane, float farPlane);
      
      /**
       * @brief Set orthographic projection (for UI/2D rendering)
       */
      void setOrthographicProjection(float left, float right, float bottom, float top, float near, float far);
      
      /**
       * @brief Handle window resize
       */
      void onWindowResize(int width, int height);
      
      /**
       * @brief Quick switch hotkeys
       */
      void setupDefaultHotkeys();
      
    private:
      // Views - simplified to single viewport
      Rendering::View activeView;   // The single active viewport
      
      // Keep for future multi-camera support
      // Rendering::View secondaryView; // Uncomment when needed
      
      // Camera controllers - kept for future multiple camera types
      std::unordered_map<CameraMode, std::unique_ptr<CameraController>> controllers;
      
      // Current state
      CameraMode currentMode = CameraMode::ENGINE;
      CameraController* activeController = nullptr;
      
      // View parameters
      float aspectRatio = 16.0f/9.0f;
      float fieldOfView = 45.0f;
      float nearPlane = 0.1f;
      float farPlane = 1000.0f;
      
      // Transition state for smooth camera switching (disabled for now)
      bool isTransitioning = false;
      float transitionTimer = 0.0f;
      float transitionDuration = 0.5f;
      // Rendering::View previousView; // Uncomment when re-enabling transitions
      
      /**
       * @brief Handle smooth transitions between cameras
       */
      void updateTransition(float deltaTime);
      
      /**
       * @brief Interpolate between two views
       */
      void interpolateViews(const Rendering::View& from, const Rendering::View& to, float t);
    };
    
  } // namespace Core
} // namespace WildCore_Engine