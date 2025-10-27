/**
 * @file application.cpp
 * @brief Application implementation - Entry point and scene setup
 * 
 * Implementation notes:
 * - Creates a 10x10x10 grid of cubes (1000 total) for performance testing
 * - Each cube shares the same mesh data (GPU memory optimization)
 * - Cubes are positioned in a centered grid with 2.0 unit spacing
 * - This is temporary test code - will be replaced with proper scene loading
 */

#include "cube_demo.hpp"
#include "engine/core/engine.hpp"
#include "engine/core/system_manager.hpp"
#include "engine/systems/render_system.hpp"
#include "engine/systems/input_system.hpp"
#include "engine/ecs/world.hpp"
#include "engine/ecs/components.hpp"
#include "engine/ecs/scene_camera.hpp"

// For cube creation
#include "engine/rendering/mesh.hpp"
#include <glm/glm.hpp>
#include <iostream>

namespace CubeDemo
{
    /**
     * Helper function to create a colored cube mesh
     * Each face has a different color for visual debugging
     * TODO: Replace with proper mesh loading system
     */
    std::unique_ptr<GameEngine::Graphics::Mesh> createCubeModel(GameEngine::Graphics::VulkanDevice& device, glm::vec3 offset)
    {
      std::vector<GameEngine::Graphics::Mesh::Vertex> vertices{
        // left face (white)
        {{-.5f, -.5f, -.5f}, {.9f, .9f, .9f}},
        {{-.5f, .5f, .5f}, {.9f, .9f, .9f}},
        {{-.5f, -.5f, .5f}, {.9f, .9f, .9f}},
        {{-.5f, -.5f, -.5f}, {.9f, .9f, .9f}},
        {{-.5f, .5f, -.5f}, {.9f, .9f, .9f}},
        {{-.5f, .5f, .5f}, {.9f, .9f, .9f}},

        // right face (yellow)
        {{.5f, -.5f, -.5f}, {.8f, .8f, .1f}},
        {{.5f, .5f, .5f}, {.8f, .8f, .1f}},
        {{.5f, -.5f, .5f}, {.8f, .8f, .1f}},
        {{.5f, -.5f, -.5f}, {.8f, .8f, .1f}},
        {{.5f, .5f, -.5f}, {.8f, .8f, .1f}},
        {{.5f, .5f, .5f}, {.8f, .8f, .1f}},

        // top face (orange)
        {{-.5f, -.5f, -.5f}, {.9f, .6f, .1f}},
        {{.5f, -.5f, -.5f}, {.9f, .6f, .1f}},
        {{.5f, -.5f, .5f}, {.9f, .6f, .1f}},
        {{.5f, -.5f, .5f}, {.9f, .6f, .1f}},
        {{-.5f, -.5f, .5f}, {.9f, .6f, .1f}},
        {{-.5f, -.5f, -.5f}, {.9f, .6f, .1f}},

        // bottom face (red)
        {{-.5f, .5f, -.5f}, {.8f, .1f, .1f}},
        {{.5f, .5f, -.5f}, {.8f, .1f, .1f}},
        {{.5f, .5f, .5f}, {.8f, .1f, .1f}},
        {{.5f, .5f, .5f}, {.8f, .1f, .1f}},
        {{-.5f, .5f, .5f}, {.8f, .1f, .1f}},
        {{-.5f, .5f, -.5f}, {.8f, .1f, .1f}},

        // front face (green)
        {{-.5f, -.5f, .5f}, {.1f, .8f, .1f}},
        {{.5f, -.5f, .5f}, {.1f, .8f, .1f}},
        {{.5f, .5f, .5f}, {.1f, .8f, .1f}},
        {{.5f, .5f, .5f}, {.1f, .8f, .1f}},
        {{-.5f, .5f, .5f}, {.1f, .8f, .1f}},
        {{-.5f, -.5f, .5f}, {.1f, .8f, .1f}},

        // back face (blue)
        {{-.5f, -.5f, -.5f}, {.1f, .1f, .8f}},
        {{.5f, -.5f, -.5f}, {.1f, .1f, .8f}},
        {{.5f, .5f, -.5f}, {.1f, .1f, .8f}},
        {{.5f, .5f, -.5f}, {.1f, .1f, .8f}},
        {{-.5f, .5f, -.5f}, {.1f, .1f, .8f}},
        {{-.5f, -.5f, -.5f}, {.1f, .1f, .8f}},
      };

      for (auto& v : vertices) {
        v.position += offset;
      }

      std::cout << "[CubeDemo] Creating cube with " << vertices.size() << " vertices\n";
      std::cout << "[CubeDemo] First vertex: pos(" << vertices[0].position.x << "," << vertices[0].position.y << "," << vertices[0].position.z 
                << ") color(" << vertices[0].color.x << "," << vertices[0].color.y << "," << vertices[0].color.z << ")\n";
      return std::make_unique<GameEngine::Graphics::Mesh>(device, vertices);
    }
    
    Application::Application()
    {
      engine = std::make_unique<WildCore_Engine::Core::Engine>();
    }
    
    Application::~Application()
    {
      // Engine cleanup handled by unique_ptr
    }
    
    void Application::run()
    {
      // Initialize engine
      engine->initialize();
      
      // Add systems
      auto systemManager = engine->getSystemManager();
      auto renderSystem = systemManager->addSystem<WildCore_Engine::Systems::MeshRenderSystem>();
      auto inputSystem = systemManager->addSystem<WildCore_Engine::Systems::InputSystem>();
      
      // Initialize systems
      systemManager->initialize(engine.get());
      
      // Create initial game objects using ECS
      auto world = engine->getWorld();
      auto device = engine->getDevice();
      
      // Create shared cube mesh for all entities (saves GPU memory)
      std::shared_ptr<GameEngine::Graphics::Mesh> cubeMesh(createCubeModel(*device, glm::vec3{0.0f}));
      
      // Create cube entities in a grid for testing frustum culling
      // Reduced for debugging
      const int gridSize = 10; // 10x10x10 = 1000 cubes for testing
      const float spacing = 2.0f;
      const float offset = -(gridSize - 1) * spacing / 2.0f; // Center the grid at origin
      
      int cubeCount = 0;
      for (int x = 0; x < gridSize; ++x)
      {
        for (int y = 0; y < gridSize; ++y)
        {
          for (int z = 0; z < gridSize; ++z)
          {
            auto entity = world->createEntity();
            
            // Add transform component
            WildCore_Engine::Components::Transform transform;
            transform.position = glm::vec3{
              offset + x * spacing,
              offset + y * spacing,
              offset + z * spacing
            };
            transform.scale = glm::vec3{1.0f};
            transform.rotation = glm::vec3{
              glm::radians(x * 36.0f),
              glm::radians(y * 36.0f),
              glm::radians(z * 36.0f)
            };
            world->addComponent(entity, transform);
            
            // Add bounding box for frustum culling
            WildCore_Engine::Components::BoundingBox bbox;
            bbox.min = glm::vec3{-0.5f};
            bbox.max = glm::vec3{0.5f};
            world->addComponent(entity, bbox);
            
            // Add mesh renderer component
            WildCore_Engine::Components::MeshRenderer meshRenderer;
            meshRenderer.mesh = cubeMesh;
            meshRenderer.color = glm::vec3{1.0f, 0.0f, 0.0f}; // Bright red for visibility
            world->addComponent(entity, meshRenderer);
            
            // Add tag component
            WildCore_Engine::Components::Tag tag;
            tag.name = "Cube_" + std::to_string(cubeCount);
            world->addComponent(entity, tag);
            
            cubeCount++;
          }
        }
      }
      
      std::cout << "Created " << cubeCount << " cube entities using ECS\n";
      
      // Create a scene camera entity to visualize frustum
      {
        auto cameraEntity = world->createEntity();
        
        // Position the scene camera - place it to the side looking at part of the cube grid
        WildCore_Engine::Components::Transform cameraTransform;
        cameraTransform.position = glm::vec3{15.0f, 5.0f, 0.0f};  // To the right side, looking left
        
        // Make it look towards the cube grid center
        glm::vec3 lookTarget = glm::vec3{0.0f, 0.0f, 0.0f};
        glm::vec3 forward = glm::normalize(lookTarget - cameraTransform.position);
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.0f, 1.0f, 0.0f}));
        glm::vec3 up = glm::cross(right, forward);
        
        world->addComponent(cameraEntity, cameraTransform);
        
        // Add scene camera component with narrow FOV to show clear culling
        WildCore_Engine::Components::SceneCamera sceneCamera;
        sceneCamera.fov = 45.0f;      // Narrower FOV to see culling better
        sceneCamera.nearPlane = 1.0f;  // Near plane
        sceneCamera.farPlane = 15.0f;  // Shorter far plane - will cull distant cubes
        sceneCamera.showFrustum = true;
        sceneCamera.frustumColor = glm::vec3{1.0f, 0.0f, 0.0f}; // Red
        sceneCamera.updateView(cameraTransform.position, forward, up);
        world->addComponent(cameraEntity, sceneCamera);
        
        // Add tag
        WildCore_Engine::Components::Tag cameraTag;
        cameraTag.name = "SceneCamera";
        world->addComponent(cameraEntity, cameraTag);
        
        // Add a small cube mesh at camera position as visual indicator
        WildCore_Engine::Components::MeshRenderer cameraMesh;
        cameraMesh.mesh = cubeMesh;
        cameraMesh.color = glm::vec3{1.0f, 0.0f, 0.0f}; // Red cube to match frustum
        world->addComponent(cameraEntity, cameraMesh);
        
        // Make camera cube smaller with scale
        cameraTransform.scale = glm::vec3{0.5f, 0.5f, 0.5f};
        
        std::cout << "Created scene camera at position (" 
                  << cameraTransform.position.x << ", " 
                  << cameraTransform.position.y << ", " 
                  << cameraTransform.position.z << ")\n";
        std::cout << "Camera frustum: FOV=" << sceneCamera.fov 
                  << " Near=" << sceneCamera.nearPlane 
                  << " Far=" << sceneCamera.farPlane << "\n";
      }
      
      // Main game loop
      while (engine->isRunning())
      {
        engine->tick();
      }
      
      // Shutdown
      engine->shutdown();
    }
    
} // namespace CubeDemo