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
#include "core/engine.hpp"
#include "ecs/world.hpp"
#include "ecs/components.hpp"
#include "ecs/scene_camera.hpp"
#include "rendering/view.hpp"
#include <vulkan/vulkan.h>
#include <iostream>

namespace WildCore_Engine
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
      cachedGameObjects.reserve(1000000);
      visibleIndices.reserve(10000);  // Expect ~10k visible at once
    }
    
    void MeshRenderSystem::update(float deltaTime)
    {
      auto renderer = engine->getRenderer();
      auto viewManager = engine->getViewManager();
      auto device = engine->getDevice();
      
      // Begin frame - returns nullptr if swap chain needs recreation
      if (auto commandBuffer = renderer->beginFrame())
      {
        renderer->beginSwapChainRenderPass(commandBuffer);
        
        // Perform frustum culling and render visible entities
        performFrustumCulling();
        updateDebugVisualization();
        renderDebugCameraVisualization(commandBuffer);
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
      visibleIndices.clear();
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
      auto viewManager = engine->getViewManager();
      auto& activeView = viewManager->getActiveView();
      
      // Update cache if needed (only when entities change)
      if (cacheNeedsUpdate)
      {
        updateCache();
      }
      // Skip transform updates - they're static cubes
      // Only update if needed for dynamic objects
      
      // Use Vulkan pipeline to render visible objects only
      if (!visibleIndices.empty())
      {
        // Debug: Print render info occasionally
        static int renderFrameCount = 0;
        if (++renderFrameCount % 60 == 0)  // Every second at 60fps
        {
          std::cout << "[RenderSystem] Rendering " << visibleIndices.size() << " objects\n";
        }
        
        // Pass cached objects and indices to render only visible ones
        vulkanPipeline->renderVisibleGameObjects(commandBuffer, cachedGameObjects, visibleIndices, activeView);
      }
      else
      {
        static int noRenderCount = 0;
        if (++noRenderCount % 60 == 0)
        {
          std::cout << "[RenderSystem] WARNING: No visible objects to render!\n";
        }
      }
    }
    
    void MeshRenderSystem::performFrustumCulling()
    {
      auto world = engine->getWorld();
      auto viewManager = engine->getViewManager();
      
      // Get the active view from ViewManager
      const Rendering::View& currentView = viewManager->getActiveView();
      
      // Clear visible indices list
      visibleIndices.clear();
      
      // Stats
      totalObjects = cachedGameObjects.size();
      culledObjects = 0;
      
      // Get entities with bounding boxes for accurate culling
      auto entities = world->getEntitiesWith<Components::MeshRenderer>();
      size_t index = 0;
      
      for (auto entity : entities)
      {
        if (index >= cachedGameObjects.size()) break;
        
        bool isVisible = true;
        
        // Check if entity has bounding box component for accurate culling
        if (world->hasComponent<Components::BoundingBox>(entity) && 
            world->hasComponent<Components::Transform>(entity))
        {
          auto& bbox = world->getComponent<Components::BoundingBox>(entity);
          auto& transform = world->getComponent<Components::Transform>(entity);
          
          // Get world space AABB
          glm::vec3 worldMin, worldMax;
          bbox.getWorldAABB(transform, worldMin, worldMax);
          
          // Test against frustum
          isVisible = currentView.frustum.isBoxVisible(worldMin, worldMax);
        }
        else if (world->hasComponent<Components::Transform>(entity))
        {
          // Fallback: Use sphere culling with position
          auto& transform = world->getComponent<Components::Transform>(entity);
          float radius = glm::length(transform.scale) * 1.0f;  // Approximate sphere
          isVisible = currentView.frustum.isSphereVisible(transform.position, radius);
        }
        
        if (isVisible)
        {
          visibleIndices.push_back(index);
        }
        else
        {
          culledObjects++;
        }
        
        index++;
      }
      
      // Print stats periodically (every 60 frames)
      static int frameCounter = 0;
      if (++frameCounter % 240 == 0)
      {
        float cullingRatio = totalObjects > 0 ? (float)culledObjects / totalObjects * 100.0f : 0;
        std::cout << "\n[RenderSystem] Frustum Culling Stats:\n";
        std::cout << "  Total Objects: " << totalObjects << "\n";
        std::cout << "  Visible: " << visibleIndices.size() << "\n";
        std::cout << "  Culled: " << culledObjects << " (" << cullingRatio << "%)\n";
        
        // Debug: Show camera position from active view
        auto viewManager = engine->getViewManager();
        const auto& activeView = viewManager->getActiveView();
        auto pos = activeView.position;
        std::cout << "  Camera Pos: (" << pos.x << ", " << pos.y << ", " << pos.z << ")\n";
        std::cout << "  Camera Forward: (" << activeView.forward.x << ", " << activeView.forward.y << ", " << activeView.forward.z << ")\n";
        std::cout << "  Near/Far: " << activeView.nearPlane << "/" << activeView.farPlane << "\n";
      }
    }
    
    void MeshRenderSystem::updateDebugVisualization()
    {
      auto world = engine->getWorld();
      auto viewManager = engine->getViewManager();
      
      // Clear previous frame's debug lines
      debugRenderer.clear();
      
      // Get the active view's frustum corners and draw them in red
      const Rendering::View& activeView = viewManager->getActiveView();
      
      // Calculate frustum corners from the active view
      glm::vec3 corners[8];
      calculateFrustumCorners(activeView, corners);
      
      // Add active camera's frustum in red
      debugRenderer.addFrustum(corners, glm::vec3(1.0f, 0.0f, 0.0f));
      
      // Add axes at camera position for orientation reference
      debugRenderer.addAxes(activeView.position, 2.0f);
      
      // Also find and draw scene camera frustums if they exist (optional, in different color)
      auto entities = world->getEntitiesWith<Components::SceneCamera>();
      for (auto entity : entities)
      {
        if (world->hasComponent<Components::SceneCamera>(entity) &&
            world->hasComponent<Components::Transform>(entity))
        {
          auto& sceneCamera = world->getComponent<Components::SceneCamera>(entity);
          auto& transform = world->getComponent<Components::Transform>(entity);
          
          if (sceneCamera.showFrustum)
          {
            // Update scene camera view based on transform
            glm::vec3 forward = glm::vec3(0.0f, 0.0f, 1.0f);  // Default forward
            float yaw = transform.rotation.y;
            float pitch = transform.rotation.x;
            forward.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
            forward.y = sin(glm::radians(pitch));
            forward.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
            forward = glm::normalize(forward);
            
            glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
            glm::vec3 up = glm::cross(right, forward);
            
            sceneCamera.updateView(transform.position, forward, up);
            
            // Get frustum corners for scene camera
            glm::vec3 sceneCamCorners[8];
            sceneCamera.getFrustumCorners(sceneCamCorners);
            
            // Add scene camera frustum in yellow to distinguish from active camera
            debugRenderer.addFrustum(sceneCamCorners, glm::vec3(1.0f, 1.0f, 0.0f));
          }
        }
      }
      
      // TODO: Actually render these debug lines using a line pipeline
      // For now, we've prepared the data for rendering
      if (debugRenderer.hasLines())
      {
        // Suppress spam by only logging occasionally
        static int frameCounter = 0;
        if (++frameCounter % 300 == 0)
        {
          std::cout << "[Debug] Frustum visualization ready with " << debugRenderer.getLines().size() << " lines\n";
        }
      }
    }
    
    void MeshRenderSystem::renderDebugCameraVisualization(VkCommandBuffer commandBuffer)
    {
      auto viewManager = engine->getViewManager();
      
      // Only render main camera visualization when in debug mode
      if (!viewManager->isInDebugMode())
      {
        return;
      }
      
      // Get the main camera's view (the one we're observing from debug camera)
      const Rendering::View& mainView = viewManager->getMainView();
      
      // Create a simple cube GameObject to represent the main camera
      GameEngine::Core::GameObject cameraObject = GameEngine::Core::GameObject::createGameObject();
      
      // Position the cube at the main camera's location
      cameraObject.transform.translation = mainView.position;
      
      // Make it a small yellow cube to represent the camera
      cameraObject.transform.scale = glm::vec3(0.5f, 0.5f, 0.5f);
      cameraObject.color = glm::vec3(1.0f, 1.0f, 0.0f); // Yellow
      
      // Use a simple cube mesh (we'll need to load or create one)
      // For now, we'll use the existing mesh from the first cached object if available
      if (!cachedGameObjects.empty() && cachedGameObjects[0].model)
      {
        cameraObject.model = cachedGameObjects[0].model;
        
        // Create a vector with just this camera object
        std::vector<GameEngine::Core::GameObject> cameraObjects;
        cameraObjects.push_back(std::move(cameraObject));
        std::vector<size_t> cameraIndices = { 0 };
        
        // Get the current debug view for rendering
        const Rendering::View& debugView = viewManager->getActiveView();
        
        // Render the camera visualization using the same pipeline
        vulkanPipeline->renderVisibleGameObjects(commandBuffer, cameraObjects, cameraIndices, debugView);
        
        // Debug output
        static int debugFrameCount = 0;
        if (++debugFrameCount % 120 == 0) // Every 2 seconds at 60fps
        {
          std::cout << "[RenderSystem] Rendering main camera at (" 
                    << mainView.position.x << ", " << mainView.position.y << ", " << mainView.position.z 
                    << ") from debug view\\n";
        }
      }
    }
    
    void MeshRenderSystem::calculateFrustumCorners(const Rendering::View& view, glm::vec3 corners[8])
    {
      // Get inverse of view-projection matrix to transform from clip space to world space
      glm::mat4 invViewProj = glm::inverse(view.projectionMatrix * view.viewMatrix);
      
      // Define the 8 corners in clip space (NDC)
      glm::vec4 clipCorners[8] = {
        // Near plane
        glm::vec4(-1.0f, -1.0f, -1.0f, 1.0f),  // bottom-left-near
        glm::vec4( 1.0f, -1.0f, -1.0f, 1.0f),  // bottom-right-near
        glm::vec4( 1.0f,  1.0f, -1.0f, 1.0f),  // top-right-near
        glm::vec4(-1.0f,  1.0f, -1.0f, 1.0f),  // top-left-near
        // Far plane
        glm::vec4(-1.0f, -1.0f,  1.0f, 1.0f),  // bottom-left-far
        glm::vec4( 1.0f, -1.0f,  1.0f, 1.0f),  // bottom-right-far
        glm::vec4( 1.0f,  1.0f,  1.0f, 1.0f),  // top-right-far
        glm::vec4(-1.0f,  1.0f,  1.0f, 1.0f)   // top-left-far
      };
      
      // Transform corners from clip space to world space
      for (int i = 0; i < 8; ++i)
      {
        glm::vec4 worldPos = invViewProj * clipCorners[i];
        corners[i] = glm::vec3(worldPos) / worldPos.w;  // Perspective divide
      }
    }
  } // namespace Systems
} // namespace WildCore_Engine
