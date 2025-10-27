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

#include "core/system_manager.hpp"
#include "rendering/vulkan/render_pipeline.hpp"
#include "rendering/vulkan/pipeline.hpp"
#include "rendering/frustum.hpp"
#include "rendering/debug_renderer.hpp"
#include "core/game_object.hpp"
#include <memory>
#include <vector>

namespace WildCore_Engine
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
      std::vector<size_t> visibleIndices;  // Indices into cachedGameObjects
      bool cacheNeedsUpdate = true;
      
      // View for rendering (contains frustum)
      // Will be set from ViewManager during update
      
      // Debug renderer for visualization
      Rendering::DebugRenderer debugRenderer;
      
      // Stats
      uint32_t totalObjects = 0;
      uint32_t culledObjects = 0;
      
      // Render entities from ECS
      void renderEntities(VkCommandBuffer commandBuffer);
      void updateCache();
      void performFrustumCulling();
      void updateDebugVisualization();
      void renderDebugCameraVisualization(VkCommandBuffer commandBuffer);
      void calculateFrustumCorners(const Rendering::View& view, glm::vec3 corners[8]);
    };
  } // namespace Systems
} // namespace WildCore_Engine