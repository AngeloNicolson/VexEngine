#include "input_system.hpp"
#include "core/engine.hpp"
#include "ecs/world.hpp"
#include "ecs/components.hpp"
#include <GLFW/glfw3.h>
#include <cmath>

namespace WildCore_Engine
{
  namespace Systems
  {
    InputSystem::InputSystem()
    {
    }
    
    InputSystem::~InputSystem()
    {
    }
    
    void InputSystem::initialize(Core::Engine* engine)
    {
      Core::System::initialize(engine);
    }
    
    void InputSystem::update(float deltaTime)
    {
      // Handle entity input for controllable entities
      handleEntityInput(deltaTime);
    }
    
    
    void InputSystem::handleEntityInput(float deltaTime)
    {
      auto world = engine->getWorld();
      auto inputManager = engine->getInputManager();
      
      // Get all entities with MechController component
      auto entities = world->getEntitiesWith<Components::MechController>();
      
      for (auto entity : entities)
      {
        if (world->hasComponent<Components::Transform>(entity))
        {
          auto& transform = world->getComponent<Components::Transform>(entity);
          auto& controller = world->getComponent<Components::MechController>(entity);
          
          // Simple movement for mechs (will be expanded later)
          glm::vec3 movement{0.0f};
          
          if (inputManager->isKeyPressed(GLFW_KEY_UP)) movement.z += 1.0f;
          if (inputManager->isKeyPressed(GLFW_KEY_DOWN)) movement.z -= 1.0f;
          if (inputManager->isKeyPressed(GLFW_KEY_LEFT)) movement.x -= 1.0f;
          if (inputManager->isKeyPressed(GLFW_KEY_RIGHT)) movement.x += 1.0f;
          
          if (glm::dot(movement, movement) > 0.0f)
          {
            movement = glm::normalize(movement) * controller.walkSpeed * deltaTime;
            transform.position += movement;
          }
        }
      }
    }
  } // namespace Systems
} // namespace WildCore_Engine