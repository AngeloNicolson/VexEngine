/**
 * @file viewport_camera_controller.hpp
 * @brief 3D application-style viewport camera controller
 */

#pragma once

#include "../camera_controller.hpp"
#include <GLFW/glfw3.h>

namespace WildCore_Engine
{
  namespace Core
  {
    /**
     * @class ViewportCameraController
     * @brief 3D application viewport-style camera (like Blender, Maya, Unity)
     * 
     * Provides orbit, pan, and zoom controls around a focus point.
     * Alt + LMB: Orbit
     * Alt + MMB: Pan  
     * Scroll: Zoom
     * Period: Reset view
     */
    class ViewportCameraController : public CameraController
    {
    public:
      ViewportCameraController();
      ~ViewportCameraController() override = default;
      
      // CameraController interface
      void update(float deltaTime, GameEngine::Input::InputManager* input) override;
      void applyToView(Rendering::View& view) override;
      glm::vec3 getPosition() const override { return position; }
      glm::vec3 getForward() const override { return glm::normalize(focusPoint - position); }
      void reset() override;
      const char* getTypeName() const override { return "Viewport"; }
      
      // Viewport specific settings
      void setFocusPoint(const glm::vec3& point) { focusPoint = point; }
      glm::vec3 getFocusPoint() const { return focusPoint; }
      
      void setOrbitSpeed(float speed) { orbitSpeed = speed; }
      void setPanSpeed(float speed) { panSpeed = speed; }
      void setZoomSpeed(float speed) { zoomSpeed = speed; }
      
      // Set view to predefined angles
      void viewFront();
      void viewBack();
      void viewLeft();
      void viewRight();
      void viewTop();
      void viewBottom();
      
    private:
      // Camera state
      glm::vec3 focusPoint{0.0f, 0.0f, 0.0f};  // Point the camera orbits around
      float distance = 20.0f;                   // Distance from focus point
      float theta = 45.0f;                      // Horizontal angle (degrees)
      float phi = 30.0f;                        // Vertical angle (degrees)
      
      // Control settings
      float orbitSpeed = 0.5f;      // Degrees per pixel
      float panSpeed = 0.01f;       // Units per pixel
      float zoomSpeed = 1.0f;       // Zoom factor per scroll unit
      float smoothing = 10.0f;      // Movement smoothing
      
      // Mouse state
      bool firstMouse = true;
      double lastMouseX = 0.0;
      double lastMouseY = 0.0;
      float scrollAccumulator = 0.0f;
      
      // Drag state for click-and-drag operations
      double dragStartX = 0.0;
      double dragStartY = 0.0;
      bool isDragging = false;
      bool wasDragging = false;
      bool isPanningWithRightMouse = false;
      
      // Smooth movement targets
      float targetDistance = distance;
      float targetTheta = theta;
      float targetPhi = phi;
      glm::vec3 targetFocusPoint = focusPoint;
      
      // Base values when drag started (for relative calculations)
      float dragStartTheta = theta;
      float dragStartPhi = phi;
      glm::vec3 dragStartFocusPoint = focusPoint;
      glm::vec3 dragStartPosition = position;
      
      // Input state
      bool altPressed = false;
      bool shiftPressed = false;
      bool previousAltPressed = false; // Track Alt key state changes
      
      /**
       * @brief Update position from spherical coordinates
       */
      void updatePositionFromSpherical();
      
      /**
       * @brief Process mouse input for orbit/pan
       */
      void processMouse(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Process keyboard shortcuts
       */
      void processKeyboard(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Process scroll wheel for zoom
       */
      void processScroll(float deltaTime, GameEngine::Input::InputManager* input);
      
      /**
       * @brief Smoothly interpolate camera parameters
       */
      void smoothUpdate(float deltaTime);
      
      /**
       * @brief Clamp angles to valid ranges
       */
      void clampAngles();
    };
    
  } // namespace Core
} // namespace WildCore_Engine