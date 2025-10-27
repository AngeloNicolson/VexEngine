/**
 * @file view_manager.cpp
 * @brief Implementation of view and camera management
 */

#include "view_manager.hpp"
#include "camera_controllers/viewport_camera_controller.hpp"
#include "camera_controllers/free_cam_controller.hpp"
#include "camera_controllers/player_camera_controller.hpp"
#include "camera_controllers/vehicle_camera_controller.hpp"
#include "../input/input_manager.hpp"
#include <GLFW/glfw3.h>
#include <iostream>

namespace WildCore_Engine
{
  namespace Core
  {
    ViewManager::ViewManager()
    {
    }
    
    ViewManager::~ViewManager()
    {
    }
    
    void ViewManager::initialize(float aspectRatio)
    {
      this->aspectRatio = aspectRatio;
      
      // Create default camera controllers
      registerController(CameraMode::ENGINE, std::make_unique<ViewportCameraController>());
      registerController(CameraMode::FREE_ROAM, std::make_unique<FreeCamController>());
      registerController(CameraMode::PLAYER, std::make_unique<PlayerCameraController>());
      registerController(CameraMode::VEHICLE, std::make_unique<VehicleCameraController>());
      
      // Debug camera controller disabled for single viewport
      // Will be re-enabled when multi-camera support is added
      
      // Configure free roam camera differently from engine camera
      if (auto* freeCam = dynamic_cast<FreeCamController*>(controllers[CameraMode::FREE_ROAM].get()))
      {
        freeCam->setMovementSpeed(20.0f);
        freeCam->setSprintMultiplier(5.0f);
      }
      
      // Set up initial view
      activeView.setPerspectiveProjection(fieldOfView, aspectRatio, nearPlane, farPlane);
      
      // Start with engine camera (will set up view matrix)
      switchToCamera(CameraMode::ENGINE);
      
      std::cout << "[ViewManager] Initialized with " << controllers.size() << " camera controllers\n";
    }
    
    void ViewManager::update(float deltaTime, GameEngine::Input::InputManager* input)
    {
      // Handle camera switching hotkeys
      if (input)
      {
        static bool f1Pressed = false, f2Pressed = false, f3Pressed = false, f4Pressed = false, f5Pressed = false;
        
        // F1 - Engine Camera
        if (input->isKeyPressed(GLFW_KEY_F1) && !f1Pressed)
        {
          f1Pressed = true;
          switchToCamera(CameraMode::ENGINE);
        }
        else if (!input->isKeyPressed(GLFW_KEY_F1))
        {
          f1Pressed = false;
        }
        
        // F2 - Free Roam Camera
        if (input->isKeyPressed(GLFW_KEY_F2) && !f2Pressed)
        {
          f2Pressed = true;
          switchToCamera(CameraMode::FREE_ROAM);
        }
        else if (!input->isKeyPressed(GLFW_KEY_F2))
        {
          f2Pressed = false;
        }
        
        // F3 - Player Camera
        if (input->isKeyPressed(GLFW_KEY_F3) && !f3Pressed)
        {
          f3Pressed = true;
          switchToCamera(CameraMode::PLAYER);
        }
        else if (!input->isKeyPressed(GLFW_KEY_F3))
        {
          f3Pressed = false;
        }
        
        // F4 - Vehicle Camera
        if (input->isKeyPressed(GLFW_KEY_F4) && !f4Pressed)
        {
          f4Pressed = true;
          switchToCamera(CameraMode::VEHICLE);
        }
        else if (!input->isKeyPressed(GLFW_KEY_F4))
        {
          f4Pressed = false;
        }
        
        // F5 - Debug Camera disabled for now (single viewport mode)
        // Uncomment when re-enabling multi-camera support
        /*
        if (input->isKeyPressed(GLFW_KEY_F5) && !f5Pressed)
        {
          f5Pressed = true;
          switchToDebugCamera();
        }
        else if (!input->isKeyPressed(GLFW_KEY_F5))
        {
          f5Pressed = false;
        }
        */
      }
      
      // Transitions disabled for single viewport
      // Uncomment when re-enabling smooth camera switching
      /*
      if (isTransitioning)
      {
        updateTransition(deltaTime);
      }
      */
      
      // Update active controller - simplified for single viewport
      if (activeController && !isTransitioning)
      {
        activeController->update(deltaTime, input);
        activeController->applyToView(activeView);
      }
    }
    
    void ViewManager::registerController(CameraMode mode, std::unique_ptr<CameraController> controller)
    {
      if (controller)
      {
        controllers[mode] = std::move(controller);
      }
    }
    
    void ViewManager::switchToCamera(CameraMode mode)
    {
      // Check if controller exists
      auto it = controllers.find(mode);
      if (it == controllers.end())
      {
        std::cerr << "[ViewManager] Camera mode not found: " << static_cast<int>(mode) << "\n";
        return;
      }
      
      // Don't switch to same camera
      if (mode == currentMode && activeController)
      {
        return;
      }
      
      // Deactivate previous controller
      if (activeController)
      {
        activeController->onDeactivate();
        
        // Transitions disabled for single viewport
        // Uncomment for smooth switching
        /*
        if (mode != currentMode)
        {
          previousView = activeView;
          isTransitioning = true;
          transitionTimer = 0.0f;
        }
        */
      }
      
      // Switch to new controller
      currentMode = mode;
      activeController = it->second.get();
      activeController->onActivate();
      
      // Immediately apply the new controller's state to the view
      activeController->applyToView(activeView);
      
      std::cout << "[ViewManager] Switched to " << activeController->getTypeName() << " camera\n";
    }
    
    void ViewManager::switchToDebugCamera()
    {
      // Debug camera disabled for single viewport mode
      // This functionality will be re-enabled when multi-camera support is added
      std::cout << "[ViewManager] Debug camera currently disabled (single viewport mode)\n";
    }
    
    void ViewManager::setProjection(float fov, float aspectRatio, float nearPlane, float farPlane)
    {
      this->fieldOfView = fov;
      this->aspectRatio = aspectRatio;
      this->nearPlane = nearPlane;
      this->farPlane = farPlane;
      
      activeView.setPerspectiveProjection(fov, aspectRatio, nearPlane, farPlane);
    }
    
    void ViewManager::setOrthographicProjection(float left, float right, float bottom, float top, float near, float far)
    {
      activeView.setOrthographicProjection(left, right, bottom, top, near, far);
    }
    
    void ViewManager::onWindowResize(int width, int height)
    {
      if (height > 0)
      {
        aspectRatio = static_cast<float>(width) / static_cast<float>(height);
        activeView.setPerspectiveProjection(fieldOfView, aspectRatio, nearPlane, farPlane);
      }
    }
    
    void ViewManager::updateTransition(float deltaTime)
    {
      // Transitions disabled for single viewport
      // Will be re-enabled when multi-camera support is added
      // For now, just apply controller state directly
      if (activeController)
      {
        activeController->applyToView(activeView);
      }
    }
    
    void ViewManager::interpolateViews(const Rendering::View& from, const Rendering::View& to, float t)
    {
      // View interpolation disabled for single viewport
      // Will be re-enabled when smooth transitions are needed
      // For now, just use the target view directly
      activeView = to;
      activeView.updateViewMatrix();
      activeView.setPerspectiveProjection(activeView.fov, aspectRatio, nearPlane, farPlane);
    }
    
    void ViewManager::setupDefaultHotkeys()
    {
      // Hotkeys are handled in update() method
      // F1 - Engine camera
      // F2 - Free roam
      // F3 - Player camera
      // F4 - Vehicle camera
    }
    
  } // namespace Core
} // namespace WildCore_Engine