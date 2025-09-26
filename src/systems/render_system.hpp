/**
 * @file render_system.hpp
 * @brief ECS system for rendering mesh components
 * 
 * This system queries the ECS world for entities with mesh and transform
 * components, then streams their data directly to the GPU for rendering.
 * It acts as the bridge between the game's ECS architecture and the
 * low-level Vulkan pipeline, without creating intermediate objects.
 */

#pragma once

#include "../core/system_manager.hpp"
#include "../rendering/vulkan/render_pipeline.hpp"
#include "../rendering/vulkan/pipeline.hpp"
#include "../core/game_object.hpp"
#include <memory>
#include <vector>

namespace VexEngine
{
  namespace Systems
  {
    class MeshRenderSystem : public Core::System
    {
    public:
      MeshRenderSystem();
      ~MeshRenderSystem() override;
      
      // System interface
      void initialize(Core::Engine* engine) override;
      void update(float deltaTime) override;
      void shutdown() override;
      
      // Priority - render should happen after all other systems
      int getPriority() const override { return 1000; }
      
      // Mark cache as needing update when entities change
      void markCacheStale() { cacheNeedsUpdate = true; }
      
    private:
      // Core Vulkan rendering pipeline
      std::unique_ptr<GameEngine::Renderer::VulkanPipeline> vulkanPipeline;
      
      // Cache for GameObject conversions (avoids per-frame allocations)
      std::vector<GameEngine::Core::GameObject> cachedGameObjects;
      bool cacheNeedsUpdate = true;
      
      // Render entities from ECS
      void renderEntities(VkCommandBuffer commandBuffer);
      void updateCache();
    };
  } // namespace Systems
} // namespace VexEngine