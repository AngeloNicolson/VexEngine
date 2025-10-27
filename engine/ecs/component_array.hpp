#pragma once

#include "entity.hpp"
#include <vector>
#include <unordered_map>
#include <cassert>

namespace WildCore_Engine
{
  namespace World
  {
    // Interface for component arrays
    class IComponentArray
    {
    public:
      virtual ~IComponentArray() = default;
      virtual void entityDestroyed(Entity entity) = 0;
    };
    
    // Templated component array - Data Oriented Design
    template<typename T>
    class ComponentArray : public IComponentArray
    {
    public:
      void insertData(Entity entity, T component)
      {
        assert(entityToIndexMap.find(entity) == entityToIndexMap.end() && 
               "Component added to same entity more than once.");
        
        // Add component at end and update maps
        size_t newIndex = components.size();
        components.push_back(component);
        entityToIndexMap[entity] = newIndex;
        indexToEntityMap[newIndex] = entity;
      }
      
      void removeData(Entity entity)
      {
        assert(entityToIndexMap.find(entity) != entityToIndexMap.end() && 
               "Removing non-existent component.");
        
        // Copy last element into deleted element's place to maintain density
        size_t indexOfRemovedEntity = entityToIndexMap[entity];
        size_t indexOfLastElement = components.size() - 1;
        components[indexOfRemovedEntity] = components[indexOfLastElement];
        
        // Update maps
        Entity entityOfLastElement = indexToEntityMap[indexOfLastElement];
        entityToIndexMap[entityOfLastElement] = indexOfRemovedEntity;
        indexToEntityMap[indexOfRemovedEntity] = entityOfLastElement;
        
        entityToIndexMap.erase(entity);
        indexToEntityMap.erase(indexOfLastElement);
        
        components.pop_back();
      }
      
      T& getData(Entity entity)
      {
        assert(entityToIndexMap.find(entity) != entityToIndexMap.end() && 
               "Retrieving non-existent component.");
        
        return components[entityToIndexMap[entity]];
      }
      
      bool hasComponent(Entity entity) const
      {
        return entityToIndexMap.find(entity) != entityToIndexMap.end();
      }
      
      void entityDestroyed(Entity entity) override
      {
        if (entityToIndexMap.find(entity) != entityToIndexMap.end())
        {
          removeData(entity);
        }
      }
      
      // Iterator support for systems to iterate over all components
      std::vector<T>& getComponents() { return components; }
      const std::vector<T>& getComponents() const { return components; }
      
      std::vector<Entity> getEntities() const
      {
        std::vector<Entity> entities;
        for (const auto& pair : entityToIndexMap)
        {
          entities.push_back(pair.first);
        }
        return entities;
      }
      
    private:
      // Packed array of components (cache-friendly)
      std::vector<T> components;
      
      // Maps for entity lookups
      std::unordered_map<Entity, size_t> entityToIndexMap;
      std::unordered_map<size_t, Entity> indexToEntityMap;
    };
    
  } // namespace World
} // namespace WildCore_Engine