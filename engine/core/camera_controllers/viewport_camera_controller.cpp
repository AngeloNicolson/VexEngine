/**
 * @file viewport_camera_controller.cpp
 * @brief Implementation of 3D application viewport camera
 */

#include "viewport_camera_controller.hpp"
#include "../../input/input_manager.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <iostream>

namespace WildCore_Engine
{
  namespace Core
  {
    ViewportCameraController::ViewportCameraController()
    {
      reset();
    }
    
    void ViewportCameraController::update(float deltaTime, GameEngine::Input::InputManager* input)
    {
      if (!input) return;
      
      processKeyboard(deltaTime, input);
      processMouse(deltaTime, input);
      processScroll(deltaTime, input);
      smoothUpdate(deltaTime);
      updatePositionFromSpherical();
    }
    
    void ViewportCameraController::processKeyboard(float deltaTime, GameEngine::Input::InputManager* input)
    {
      // Track Alt and Shift modifiers
      previousAltPressed = altPressed;
      altPressed = input->isKeyPressed(GLFW_KEY_LEFT_ALT) || input->isKeyPressed(GLFW_KEY_RIGHT_ALT);
      shiftPressed = input->isKeyPressed(GLFW_KEY_LEFT_SHIFT) || input->isKeyPressed(GLFW_KEY_RIGHT_SHIFT);
      
      // Period key - reset camera to default view
      static bool periodPressed = false;
      if (input->isKeyPressed(GLFW_KEY_PERIOD) && !periodPressed)
      {
        periodPressed = true;
        reset();
        std::cout << "[ViewportCamera] Reset to default view\n";
      }
      else if (!input->isKeyPressed(GLFW_KEY_PERIOD))
      {
        periodPressed = false;
      }
      
      // Numpad shortcuts for orthographic-style views
      static bool numpad1Pressed = false, numpad3Pressed = false, numpad7Pressed = false;
      static bool numpad9Pressed = false, numpadCtrl1 = false, numpadCtrl3 = false, numpadCtrl7 = false;
      
      // Numpad 1 - Front view
      if (input->isKeyPressed(GLFW_KEY_KP_1))
      {
        if (!numpad1Pressed)
        {
          numpad1Pressed = true;
          if (input->isKeyPressed(GLFW_KEY_LEFT_CONTROL))
          {
            viewBack();
            std::cout << "[ViewportCamera] Back view\n";
          }
          else
          {
            viewFront();
            std::cout << "[ViewportCamera] Front view\n";
          }
        }
      }
      else
      {
        numpad1Pressed = false;
      }
      
      // Numpad 3 - Right view
      if (input->isKeyPressed(GLFW_KEY_KP_3))
      {
        if (!numpad3Pressed)
        {
          numpad3Pressed = true;
          if (input->isKeyPressed(GLFW_KEY_LEFT_CONTROL))
          {
            viewLeft();
            std::cout << "[ViewportCamera] Left view\n";
          }
          else
          {
            viewRight();
            std::cout << "[ViewportCamera] Right view\n";
          }
        }
      }
      else
      {
        numpad3Pressed = false;
      }
      
      // Numpad 7 - Top view
      if (input->isKeyPressed(GLFW_KEY_KP_7))
      {
        if (!numpad7Pressed)
        {
          numpad7Pressed = true;
          if (input->isKeyPressed(GLFW_KEY_LEFT_CONTROL))
          {
            viewBottom();
            std::cout << "[ViewportCamera] Bottom view\n";
          }
          else
          {
            viewTop();
            std::cout << "[ViewportCamera] Top view\n";
          }
        }
      }
      else
      {
        numpad7Pressed = false;
      }
    }
    
    void ViewportCameraController::processMouse(float deltaTime, GameEngine::Input::InputManager* input)
    {
      auto mousePos = input->getMousePosition();
      
      if (firstMouse)
      {
        lastMouseX = mousePos.x;
        lastMouseY = mousePos.y;
        firstMouse = false;
        return;
      }
      
      bool currentlyDragging = false;
      
      // Middle Mouse Button - Orbit (click and drag)
      if (input->isMouseButtonPressed(GLFW_MOUSE_BUTTON_MIDDLE))
      {
        if (!isDragging)
        {
          // Start new drag operation
          isDragging = true;
          dragStartX = mousePos.x;
          dragStartY = mousePos.y;
          dragStartTheta = theta;  // Store current angles as base
          dragStartPhi = phi;
        }
        
        // Calculate total drag distance from click start
        double totalDragX = mousePos.x - dragStartX;
        double totalDragY = mousePos.y - dragStartY;
        
        // Apply rotation based on total drag distance from start - immediate, no smoothing
        theta = dragStartTheta - static_cast<float>(totalDragX) * orbitSpeed;
        phi = dragStartPhi + static_cast<float>(totalDragY) * orbitSpeed;
        clampAngles();
        currentlyDragging = true;
      }
      // Right Mouse Button - Pan camera and focus together
      else if (input->isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT))
      {
        if (!isDragging)
        {
          // Start new drag operation
          isDragging = true;
          dragStartX = mousePos.x;
          dragStartY = mousePos.y;
          dragStartFocusPoint = focusPoint;  // Store current focus point as base
          dragStartPosition = position;      // Store current camera position as base
        }
        
        // Calculate total drag distance from click start
        double totalDragX = mousePos.x - dragStartX;
        double totalDragY = mousePos.y - dragStartY;
        
        // Calculate camera's screen-space vectors (right and up in view space) using START position
        glm::vec3 cameraForward = glm::normalize(dragStartFocusPoint - dragStartPosition);
        glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 cameraRight = glm::normalize(glm::cross(cameraForward, worldUp));
        glm::vec3 cameraUp = glm::normalize(glm::cross(cameraRight, cameraForward));
        
        // Calculate pan delta in screen space (inverted left/right, reduced sensitivity)
        float panX = static_cast<float>(totalDragX) * panSpeed * distance * 0.1f;  // Inverted X, less sensitive
        float panY = static_cast<float>(totalDragY) * panSpeed * distance * 0.1f;  // Less sensitive
        glm::vec3 panDelta = cameraRight * panX + cameraUp * panY;
        
        // Move BOTH camera position and focus point by the same delta - immediately, no smoothing
        focusPoint = dragStartFocusPoint + panDelta;  // Direct update, no smoothing
        position = dragStartPosition + panDelta;      // Direct position update, no spherical calculation
        
        currentlyDragging = true;
        isPanningWithRightMouse = true;
      }
      
      // Update drag state
      wasDragging = isDragging;
      if (!currentlyDragging)
      {
        isDragging = false;
        isPanningWithRightMouse = false;
      }
      
      lastMouseX = mousePos.x;
      lastMouseY = mousePos.y;
    }
    
    void ViewportCameraController::processScroll(float deltaTime, GameEngine::Input::InputManager* input)
    {
      // Mouse wheel zoom
      glm::vec2 scrollDelta = input->getScrollDelta();
      if (scrollDelta.y != 0.0f)
      {
        // Scroll up (positive) zooms in, scroll down (negative) zooms out - immediate, no smoothing
        float zoomFactor = 1.0f - (scrollDelta.y * zoomSpeed * 0.1f);
        distance *= zoomFactor;
        
        // Reset scroll delta after processing
        input->resetScrollDelta();
      }
      
      // Keyboard zoom as backup (+ and - keys) - immediate, no smoothing
      if (input->isKeyPressed(GLFW_KEY_EQUAL) || input->isKeyPressed(GLFW_KEY_KP_ADD))
      {
        distance *= 0.95f; // Zoom in
      }
      else if (input->isKeyPressed(GLFW_KEY_MINUS) || input->isKeyPressed(GLFW_KEY_KP_SUBTRACT))
      {
        distance *= 1.05f; // Zoom out
      }
      
      // Clamp distance to reasonable bounds
      distance = std::clamp(distance, 0.5f, 200.0f);
    }
    
    void ViewportCameraController::smoothUpdate(float deltaTime)
    {
      // No smoothing for viewport camera - all movements are immediate
      // This function is kept for interface compatibility but does nothing
    }
    
    void ViewportCameraController::updatePositionFromSpherical()
    {
      // Only update position from spherical coords if not currently panning with right mouse
      // (during right mouse pan, position is set directly)
      if (!isPanningWithRightMouse)
      {
        // Convert spherical coordinates to Cartesian
        float radTheta = glm::radians(theta);
        float radPhi = glm::radians(phi);
        
        position.x = focusPoint.x + distance * cos(radPhi) * sin(radTheta);
        position.y = focusPoint.y + distance * sin(radPhi);
        position.z = focusPoint.z + distance * cos(radPhi) * cos(radTheta);
      }
    }
    
    void ViewportCameraController::clampAngles()
    {
      // Clamp phi to prevent camera flipping
      phi = std::clamp(phi, -89.0f, 89.0f);
      
      // Wrap theta to [0, 360]
      while (theta > 360.0f) theta -= 360.0f;
      while (theta < 0.0f) theta += 360.0f;
    }
    
    void ViewportCameraController::applyToView(Rendering::View& view)
    {
      // Calculate view vectors
      glm::vec3 forward = glm::normalize(focusPoint - position);
      glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
      glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));
      glm::vec3 up = glm::normalize(glm::cross(right, forward));
      
      // Update view
      view.position = position;
      view.forward = forward;
      view.up = up;
      view.right = right;
      
      view.updateViewMatrix();
    }
    
    void ViewportCameraController::reset()
    {
      // Default view: looking at origin from a nice angle - immediate reset
      distance = 20.0f;
      theta = 45.0f;   // 45 degrees around Y axis
      phi = 30.0f;     // 30 degrees elevation
      focusPoint = glm::vec3(0.0f, 0.0f, 0.0f);
      
      updatePositionFromSpherical();
    }
    
    // Predefined view angles - immediate, no smoothing
    void ViewportCameraController::viewFront()
    {
      theta = 0.0f;
      phi = 0.0f;
    }
    
    void ViewportCameraController::viewBack()
    {
      theta = 180.0f;
      phi = 0.0f;
    }
    
    void ViewportCameraController::viewLeft()
    {
      theta = -90.0f;
      phi = 0.0f;
    }
    
    void ViewportCameraController::viewRight()
    {
      theta = 90.0f;
      phi = 0.0f;
    }
    
    void ViewportCameraController::viewTop()
    {
      theta = 0.0f;
      phi = 89.0f;
    }
    
    void ViewportCameraController::viewBottom()
    {
      theta = 0.0f;
      phi = -89.0f;
    }
    
  } // namespace Core
} // namespace WildCore_Engine