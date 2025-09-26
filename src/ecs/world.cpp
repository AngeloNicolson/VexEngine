#include "world.hpp"
#include "components.hpp"

namespace VexEngine
{
  namespace Core
  {
    World::World()
    {
    }
    
    World::~World()
    {
    }
    
    void World::initialize()
    {
      // Register all component types
      registerComponent<Components::Transform>();
      registerComponent<Components::MeshRenderer>();
      registerComponent<Components::Tag>();
      registerComponent<Components::Velocity>();
      registerComponent<Components::MechController>();
      registerComponent<Components::Health>();
    }
    
    void World::cleanup()
    {
      // Clear all component arrays
      componentArrays.clear();
      componentTypes.clear();
      
      // Reset entity management
      while (!availableEntities.empty())
      {
        availableEntities.pop();
      }
      livingEntityCount = 0;
      nextEntity = 1;
    }
    
    ::VexEngine::World::Entity World::createEntity()
    {
      ::VexEngine::World::Entity entity;
      
      // Reuse destroyed entity ID if available
      if (!availableEntities.empty())
      {
        entity = availableEntities.front();
        availableEntities.pop();
      }
      else
      {
        entity = nextEntity++;
      }
      
      livingEntityCount++;
      return entity;
    }
    
    void World::destroyEntity(::VexEngine::World::Entity entity)
    {
      // Notify each component array that entity has been destroyed
      for (auto const& pair : componentArrays)
      {
        auto const& component = pair.second;
        component->entityDestroyed(entity);
      }
      
      // Make entity ID available for reuse
      availableEntities.push(entity);
      livingEntityCount--;
    }
    
    bool World::isValid(::VexEngine::World::Entity entity) const
    {
      return entity != ::VexEngine::World::INVALID_ENTITY && entity < nextEntity;
    }
  } // namespace Core
} // namespace VexEngine