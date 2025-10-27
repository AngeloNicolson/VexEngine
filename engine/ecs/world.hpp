/**
 * @file world.hpp
 * @brief ECS World management for entities and components
 * @author Angelo Nicolson
 * @date 2024
 */

#pragma once

#include "entity.hpp"
#include "component_array.hpp"
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <queue>

namespace WildCore_Engine
{
  namespace Core
  {
    /**
     * @class World
     * @brief Manages all entities and components in the ECS architecture
     * 
     * The World class is the central manager for the Entity Component System.
     * It handles entity creation/destruction, component registration, and
     * provides efficient access to entities with specific component combinations.
     * Uses data-oriented design for cache-friendly component storage.
     */
    class World
    {
    public:
      World();
      ~World();
      
      // Delete copy constructors
      World(const World&) = delete;
      World& operator=(const World&) = delete;
      
      // Lifecycle
      void initialize();
      void cleanup();
      
      // Entity management
      ::WildCore_Engine::World::Entity createEntity();
      void destroyEntity(::WildCore_Engine::World::Entity entity);
      bool isValid(::WildCore_Engine::World::Entity entity) const;
      
      /**
       * @brief Register a new component type with the world
       * @tparam T The component type to register
       */
      template<typename T>
      void registerComponent()
      {
        const char* typeName = typeid(T).name();
        assert(componentTypes.find(typeName) == componentTypes.end() && 
               "Registering component type more than once.");
        
        componentTypes.insert({typeName, nextComponentType++});
        componentArrays.insert({typeName, std::make_shared<::WildCore_Engine::World::ComponentArray<T>>()});
      }
      
      /**
       * @brief Add a component to an entity
       * @tparam T The component type
       * @param entity The entity to add the component to
       * @param component The component data to add
       */
      template<typename T>
      void addComponent(::WildCore_Engine::World::Entity entity, T component)
      {
        getComponentArray<T>()->insertData(entity, component);
      }
      
      /**
       * @brief Remove a component from an entity
       * @tparam T The component type to remove
       * @param entity The entity to remove the component from
       */
      template<typename T>
      void removeComponent(::WildCore_Engine::World::Entity entity)
      {
        getComponentArray<T>()->removeData(entity);
      }
      
      /**
       * @brief Get a component from an entity
       * @tparam T The component type to retrieve
       * @param entity The entity to get the component from
       * @return Reference to the component data
       */
      template<typename T>
      T& getComponent(::WildCore_Engine::World::Entity entity)
      {
        return getComponentArray<T>()->getData(entity);
      }
      
      /**
       * @brief Check if an entity has a specific component
       * @tparam T The component type to check for
       * @param entity The entity to check
       * @return true if entity has the component, false otherwise
       */
      template<typename T>
      bool hasComponent(::WildCore_Engine::World::Entity entity)
      {
        return getComponentArray<T>()->hasComponent(entity);
      }
      
      template<typename T>
      std::shared_ptr<::WildCore_Engine::World::ComponentArray<T>> getComponentArray()
      {
        const char* typeName = typeid(T).name();
        assert(componentTypes.find(typeName) != componentTypes.end() && 
               "Component not registered before use.");
        
        return std::static_pointer_cast<::WildCore_Engine::World::ComponentArray<T>>(componentArrays[typeName]);
      }
      
      // Get all entities with a specific component
      template<typename T>
      std::vector<::WildCore_Engine::World::Entity> getEntitiesWith()
      {
        return getComponentArray<T>()->getEntities();
      }
      
    private:
      // Entity management
      std::queue<::WildCore_Engine::World::Entity> availableEntities;
      uint32_t livingEntityCount = 0;
      uint32_t nextEntity = 1;  // Start at 1, 0 is INVALID_ENTITY
      
      // Component management  
      std::unordered_map<const char*, ::WildCore_Engine::World::ComponentType> componentTypes;
      std::unordered_map<const char*, std::shared_ptr<::WildCore_Engine::World::IComponentArray>> componentArrays;
      ::WildCore_Engine::World::ComponentType nextComponentType = 0;
    };
  } // namespace Core
} // namespace WildCore_Engine