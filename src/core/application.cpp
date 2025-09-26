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

#include "application.hpp"
#include "engine.hpp"
#include "system_manager.hpp"
#include "../systems/render_system.hpp"
#include "../systems/input_system.hpp"
#include "../ecs/world.hpp"
#include "../ecs/components.hpp"

// Temporary - for migrating existing cube creation
#include "../rendering/mesh.hpp"
#include <glm/glm.hpp>
#include <iostream>

namespace VexEngine
{
  namespace Core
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

      return std::make_unique<GameEngine::Graphics::Mesh>(device, vertices);
    }
    
    Application::Application()
    {
      engine = std::make_unique<Engine>();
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
      auto renderSystem = systemManager->addSystem<Systems::MeshRenderSystem>();
      auto inputSystem = systemManager->addSystem<Systems::InputSystem>();
      
      // Initialize systems
      systemManager->initialize(engine.get());
      
      // Create initial game objects using ECS
      auto world = engine->getWorld();
      auto device = engine->getDevice();
      
      // Create shared cube mesh for all entities (saves GPU memory)
      std::shared_ptr<GameEngine::Graphics::Mesh> cubeMesh(createCubeModel(*device, glm::vec3{0.0f}));
      
      // Create 1000 cube entities in a 10x10x10 grid for performance testing
      // This tests the ECS system's ability to handle many entities efficiently
      const int gridSize = 10; // 10x10x10 = 1000 cubes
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
            Components::Transform transform;
            transform.position = glm::vec3{
              offset + x * spacing,
              offset + y * spacing,
              offset + z * spacing
            };
            transform.scale = glm::vec3{0.3f};
            transform.rotation = glm::vec3{
              glm::radians(x * 36.0f),
              glm::radians(y * 36.0f),
              glm::radians(z * 36.0f)
            };
            world->addComponent(entity, transform);
            
            // Add mesh renderer component
            Components::MeshRenderer meshRenderer;
            meshRenderer.mesh = cubeMesh;
            meshRenderer.color = glm::vec3{1.0f};
            world->addComponent(entity, meshRenderer);
            
            // Add tag component
            Components::Tag tag;
            tag.name = "Cube_" + std::to_string(cubeCount);
            world->addComponent(entity, tag);
            
            cubeCount++;
          }
        }
      }
      
      std::cout << "Created " << cubeCount << " cube entities using ECS\n";
      
      // Main game loop
      while (engine->isRunning())
      {
        engine->tick();
      }
      
      // Shutdown
      engine->shutdown();
    }
    
  } // namespace Core
} // namespace VexEngine