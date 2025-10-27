#include "system_manager.hpp"
#include "engine.hpp"
#include <algorithm>

namespace WildCore_Engine
{
  namespace Core
  {
    SystemManager::SystemManager()
    {
    }
    
    SystemManager::~SystemManager()
    {
      // Systems are automatically cleaned up by unique_ptr
    }
    
    void SystemManager::initialize(Engine* engine)
    {
      this->engine = engine;
      
      // Sort systems by priority
      std::sort(systems.begin(), systems.end(), 
        [](const auto& a, const auto& b) {
          return a->getPriority() < b->getPriority();
        });
      
      // Initialize all systems
      for (auto& system : systems)
      {
        system->initialize(engine);
      }
    }
    
    void SystemManager::update(float deltaTime)
    {
      // Update all systems in priority order
      for (auto& system : systems)
      {
        system->update(deltaTime);
      }
    }
    
    void SystemManager::shutdown()
    {
      // Shutdown all systems in reverse order
      for (auto it = systems.rbegin(); it != systems.rend(); ++it)
      {
        (*it)->shutdown();
      }
    }
  } // namespace Core
} // namespace WildCore_Engine