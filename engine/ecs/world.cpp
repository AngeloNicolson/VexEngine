#include "world.hpp"
#include "components.hpp"
#include "scene_camera.hpp"

namespace WildCore_Engine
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
      registerComponent<Components::BoundingBox>();
      registerComponent<Components::MeshRenderer>();
      registerComponent<Components::Tag>();
      registerComponent<Components::Velocity>();
      registerComponent<Components::MechController>();
      registerComponent<Components::Health>();
      registerComponent<Components::SceneCamera>();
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
    
    ::WildCore_Engine::World::Entity World::createEntity()
    {
      ::WildCore_Engine::World::Entity entity;
      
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
    
    void World::destroyEntity(::WildCore_Engine::World::Entity entity)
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
    
    bool World::isValid(::WildCore_Engine::World::Entity entity) const
    {
      return entity != ::WildCore_Engine::World::INVALID_ENTITY && entity < nextEntity;
    }
  } // namespace Core
} // namespace WildCore_Engine