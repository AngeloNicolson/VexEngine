/**
 * @file engine.cpp
 * @brief Engine implementation - Core game loop and subsystem management
 * 
 * Implementation notes:
 * - Initializes subsystems in dependency order (window -> device -> renderer)
 * - Uses steady_clock for frame-rate independent timing
 * - Systems are updated in priority order each frame
 * - vkDeviceWaitIdle() in shutdown ensures GPU operations complete
 */

#include "engine.hpp"
#include "system_manager.hpp"
#include "ecs/world.hpp"
#include <GLFW/glfw3.h>

namespace WildCore_Engine
{
  namespace Core
  {
    Engine::Engine() 
      : window(std::make_unique<GameEngine::Platform::VulkanWindow>(800, 600, "WildCore_Engine")),
        device(std::make_unique<GameEngine::Graphics::VulkanDevice>(*window)),
        renderer(std::make_unique<GameEngine::Renderer::Renderer>(*window, *device)),
        inputManager(std::make_unique<GameEngine::Input::InputManager>(*window)),
        systemManager(std::make_unique<SystemManager>()),
        world(std::make_unique<World>())
    {
      lastFrameTime = std::chrono::steady_clock::now();
    }
    
    Engine::~Engine() 
    {
      // Cleanup happens in reverse order of construction due to unique_ptrs
    }
    
    void Engine::initialize()
    {
      // Initialize ViewManager with aspect ratio
      float aspect = static_cast<float>(800) / static_cast<float>(600);
      viewManager = std::make_unique<ViewManager>();
      viewManager->initialize(aspect);
      
      // Initialize systems - they will register themselves with priority values
      systemManager->initialize(this);
      
      // Initialize ECS world
      world->initialize();
    }
    
    void Engine::tick()
    {
      // Update timing
      updateDeltaTime();
      
      // Poll events and update input
      glfwPollEvents();
      inputManager->update();
      
      // Update ViewManager (handles camera switching and controls)
      if (viewManager)
      {
        viewManager->update(deltaTime, inputManager.get());
      }
      
      // Update all systems
      systemManager->update(deltaTime);
      
      // Check if window should close
      running = !window->shouldClose();
    }
    
    void Engine::shutdown()
    {
      // TODO: Performance issue - vkDeviceWaitIdle causes CPU stall
      // Should use fence-based synchronization instead
      vkDeviceWaitIdle(device->device());
      
      // Shutdown systems in reverse order
      systemManager->shutdown();
    }
    
    bool Engine::isRunning() const
    {
      return running;
    }
    
    void Engine::updateDeltaTime()
    {
      auto currentTime = std::chrono::steady_clock::now();
      deltaTime = std::chrono::duration<float, std::chrono::seconds::period>(
        currentTime - lastFrameTime).count();
      lastFrameTime = currentTime;
    }
  } // namespace Core
} // namespace WildCore_Engine