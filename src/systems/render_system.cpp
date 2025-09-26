/**
 * @file render_system.cpp
 * @brief ECS system for rendering mesh components implementation
 * 
 * Bridges the ECS world with the low-level Vulkan rendering pipeline.
 * Caches GameObject conversions to avoid per-frame allocations and
 * streams entity data efficiently to the GPU.
 * 
 * Performance optimizations:
 * - Caches GameObjects to avoid allocations each frame
 * - Only updates cache when entities change (cacheNeedsUpdate flag)
 * - Reserves space for 1000 objects upfront
 * 
 * TODO: Remove vkDeviceWaitIdle() call - causes CPU stalls
 * TODO: Implement proper frame synchronization with fences
 */

#include "render_system.hpp"
#include "../core/engine.hpp"
#include "../ecs/world.hpp"
#include "../ecs/components.hpp"
#include <vulkan/vulkan.h>

namespace VexEngine
{
  namespace Systems
  {
    MeshRenderSystem::MeshRenderSystem()
    {
    }
    
    MeshRenderSystem::~MeshRenderSystem()
    {
    }
    
    void MeshRenderSystem::initialize(Core::Engine* engine)
    {
      Core::System::initialize(engine);
      
      // Initialize the Vulkan rendering pipeline
      auto device = engine->getDevice();
      auto renderer = engine->getRenderer();
      vulkanPipeline = std::make_unique<GameEngine::Renderer::VulkanPipeline>(
        *device, renderer->getSwapChainRenderPass());
      
      // Reserve space for cached objects (optimization)
      cachedGameObjects.reserve(1000);
    }
    
    void MeshRenderSystem::update(float deltaTime)
    {
      auto renderer = engine->getRenderer();
      auto camera = engine->getCamera();
      auto device = engine->getDevice();
      
      // Begin frame - returns nullptr if swap chain needs recreation
      if (auto commandBuffer = renderer->beginFrame())
      {
        renderer->beginSwapChainRenderPass(commandBuffer);
        
        // Render entities from ECS
        renderEntities(commandBuffer);
        
        renderer->endSwapChainRenderPass(commandBuffer);
        renderer->endFrame();
      }
      
      // REMOVED: vkDeviceWaitIdle - This was causing 95% CPU usage!
      // Synchronization is handled by swap chain presentation
    }
    
    void MeshRenderSystem::shutdown()
    {
      vulkanPipeline.reset();
      cachedGameObjects.clear();
    }
    
    void MeshRenderSystem::updateCache()
    {
      auto world = engine->getWorld();
      
      // Clear and rebuild cache
      cachedGameObjects.clear();
      
      // Get all entities with both Transform and MeshRenderer components
      auto entities = world->getEntitiesWith<Components::MeshRenderer>();
      
      for (auto entity : entities)
      {
        if (world->hasComponent<Components::Transform>(entity))
        {
          auto& transform = world->getComponent<Components::Transform>(entity);
          auto& meshRenderer = world->getComponent<Components::MeshRenderer>(entity);
          
          if (meshRenderer.mesh)
          {
            // Create GameObject for rendering (cached, not per-frame)
            GameEngine::Core::GameObject obj = GameEngine::Core::GameObject::createGameObject();
            obj.model = meshRenderer.mesh;
            obj.color = meshRenderer.color;
            obj.transform.translation = transform.position;
            obj.transform.rotation = transform.rotation;
            obj.transform.scale = transform.scale;
            
            cachedGameObjects.push_back(std::move(obj));
          }
        }
      }
      
      cacheNeedsUpdate = false;
    }
    
    void MeshRenderSystem::renderEntities(VkCommandBuffer commandBuffer)
    {
      auto world = engine->getWorld();
      auto camera = engine->getCamera();
      
      // Update cache if needed (only when entities change)
      if (cacheNeedsUpdate)
      {
        updateCache();
      }
      else
      {
        // Update transforms for existing cached objects
        auto entities = world->getEntitiesWith<Components::MeshRenderer>();
        size_t index = 0;
        
        for (auto entity : entities)
        {
          if (index >= cachedGameObjects.size()) break;
          
          if (world->hasComponent<Components::Transform>(entity))
          {
            auto& transform = world->getComponent<Components::Transform>(entity);
            auto& cachedObj = cachedGameObjects[index];
            
            // Update transform only (no allocation)
            cachedObj.transform.translation = transform.position;
            cachedObj.transform.rotation = transform.rotation;
            cachedObj.transform.scale = transform.scale;
            
            index++;
          }
        }
      }
      
      // Use Vulkan pipeline to render cached objects
      if (!cachedGameObjects.empty())
      {
        vulkanPipeline->renderGameObjects(commandBuffer, cachedGameObjects, *camera);
      }
    }
  } // namespace Systems
} // namespace VexEngine