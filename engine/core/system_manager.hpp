/**
 * @file system_manager.hpp
 * @brief System management for the Entity Component System architecture
 * @author Angelo Nicolson
 * @date 2024
 */

#pragma once

#include <vector>
#include <memory>
#include <typeindex>
#include <unordered_map>

namespace WildCore_Engine
{
  namespace Core
  {
    class Engine;
    class System;
    
    /**
     * @class SystemManager
     * @brief Manages all ECS systems and their update order
     * 
     * The SystemManager is responsible for registering, initializing,
     * updating, and shutting down all game systems. Systems are updated
     * in priority order (lower priority values execute first).
     */
    class SystemManager
    {
    public:
      SystemManager();
      ~SystemManager();
      
      // Delete copy constructors
      SystemManager(const SystemManager&) = delete;
      SystemManager& operator=(const SystemManager&) = delete;
      
      // Lifecycle
      void initialize(Engine* engine);
      void update(float deltaTime);
      void shutdown();
      
      /**
       * @brief Add a new system to the manager
       * @tparam T The system type to add
       * @tparam Args Constructor argument types
       * @param args Arguments to forward to the system constructor
       * @return Pointer to the newly created system
       */
      template<typename T, typename... Args>
      T* addSystem(Args&&... args)
      {
        auto system = std::make_unique<T>(std::forward<Args>(args)...);
        T* ptr = system.get();
        systems.push_back(std::move(system));
        systemMap[std::type_index(typeid(T))] = ptr;
        return ptr;
      }
      
      /**
       * @brief Get a system by type
       * @tparam T The system type to retrieve
       * @return Pointer to the system, or nullptr if not found
       */
      template<typename T>
      T* getSystem()
      {
        auto it = systemMap.find(std::type_index(typeid(T)));
        if (it != systemMap.end())
        {
          return static_cast<T*>(it->second);
        }
        return nullptr;
      }
      
    private:
      std::vector<std::unique_ptr<System>> systems;
      std::unordered_map<std::type_index, System*> systemMap;
      Engine* engine = nullptr;
    };
    
    /**
     * @class System
     * @brief Base class for all ECS systems
     * 
     * Systems process entities with specific component combinations.
     * They are updated each frame and can have priorities to control
     * execution order.
     */
    class System
    {
    public:
      System() = default;
      virtual ~System() = default;
      
      /**
       * @brief Initialize the system with engine reference
       * @param engine Pointer to the main engine
       */
      virtual void initialize(Engine* engine) { this->engine = engine; }
      
      /**
       * @brief Update the system for one frame
       * @param deltaTime Time elapsed since last frame in seconds
       */
      virtual void update(float deltaTime) = 0;
      
      /**
       * @brief Cleanup system resources
       */
      virtual void shutdown() {}
      
      /**
       * @brief Check if this system can run in parallel with others
       * @return true if parallelizable, false otherwise
       */
      virtual bool canRunParallel() const { return false; }
      
      /**
       * @brief Get system execution priority
       * @return Priority value (lower executes first)
       */
      virtual int getPriority() const { return 0; }
      
    protected:
      Engine* engine = nullptr;
    };
    
  } // namespace Core
} // namespace WildCore_Engine