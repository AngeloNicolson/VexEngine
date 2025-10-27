/**
 * @file engine.hpp
 * @brief Core engine orchestrator managing all WildCore_Engine subsystems
 * @author Angelo Nicolson
 * @date 2024
 * 
 * The Engine class is the heart of WildCore_Engine, coordinating all major subsystems
 * including rendering, input, ECS world management, and frame timing.
 */

#pragma once

#include "platform/window.hpp"
#include "rendering/vulkan/device.hpp"
#include "rendering/renderer.hpp"
#include "input/input_manager.hpp"
#include "view_manager.hpp"
#include <memory>
#include <chrono>

namespace WildCore_Engine
{
  namespace Core
  {
    class SystemManager;
    class World;
    
    /**
     * @class Engine
     * @brief Main engine class that manages all game subsystems
     * 
     * The Engine class follows a singleton-like pattern (non-copyable) and owns
     * all major subsystems. It manages the game loop, timing, and coordinates
     * updates between systems using the ECS architecture.
     */
    class Engine
    {
    public:
      Engine();
      ~Engine();
      
      // Delete copy constructors
      Engine(const Engine&) = delete;
      Engine& operator=(const Engine&) = delete;
      
      /**
       * @brief Initialize all engine subsystems
       * Sets up window, Vulkan device, renderer, and ECS world
       */
      void initialize();
      
      /**
       * @brief Execute one frame of the game loop
       * Updates delta time, polls input, and updates all systems
       */
      void tick();
      
      /**
       * @brief Cleanly shutdown all engine subsystems
       * Waits for GPU operations to complete before cleanup
       */
      void shutdown();
      
      // State queries
      bool isRunning() const;
      float getDeltaTime() const { return deltaTime; }
      
      // System access
      SystemManager* getSystemManager() { return systemManager.get(); }
      World* getWorld() { return world.get(); }
      GameEngine::Platform::VulkanWindow* getWindow() { return window.get(); }
      GameEngine::Graphics::VulkanDevice* getDevice() { return device.get(); }
      GameEngine::Renderer::Renderer* getRenderer() { return renderer.get(); }
      GameEngine::Input::InputManager* getInputManager() { return inputManager.get(); }
      ViewManager* getViewManager() { return viewManager.get(); }
      
    private:
      // Core systems - preserving existing infrastructure
      std::unique_ptr<GameEngine::Platform::VulkanWindow> window;
      std::unique_ptr<GameEngine::Graphics::VulkanDevice> device;
      std::unique_ptr<GameEngine::Renderer::Renderer> renderer;
      std::unique_ptr<GameEngine::Input::InputManager> inputManager;
      
      // New engine systems
      std::unique_ptr<SystemManager> systemManager;
      std::unique_ptr<World> world;
      std::unique_ptr<ViewManager> viewManager;
      
      // Timing
      std::chrono::steady_clock::time_point lastFrameTime;
      float deltaTime = 0.0f;
      
      // State
      bool running = true;
      
      // Helper methods
      void updateDeltaTime();
      
      // Configuration
      static constexpr int WIDTH = 800;
      static constexpr int HEIGHT = 600;
    };
  } // namespace Core
} // namespace WildCore_Engine