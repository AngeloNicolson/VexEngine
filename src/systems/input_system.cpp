#include "input_system.hpp"
#include "../core/engine.hpp"
#include "../ecs/world.hpp"
#include "../ecs/components.hpp"
#include <GLFW/glfw3.h>
#include <cmath>

namespace VexEngine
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
      // Handle camera movement (same as original application)
      handleCameraInput(deltaTime);
      
      // Handle entity input for controllable entities
      handleEntityInput(deltaTime);
    }
    
    void InputSystem::handleCameraInput(float deltaTime)
    {
      auto inputManager = engine->getInputManager();
      auto camera = engine->getCamera();
      
      glm::vec3 moveDir{0.0f};
      
      // Keyboard movement
      if (inputManager->isKeyPressed(GLFW_KEY_W)) moveDir.z += 1.0f;
      if (inputManager->isKeyPressed(GLFW_KEY_S)) moveDir.z -= 1.0f;
      if (inputManager->isKeyPressed(GLFW_KEY_A)) moveDir.x -= 1.0f;
      if (inputManager->isKeyPressed(GLFW_KEY_D)) moveDir.x += 1.0f;
      if (inputManager->isKeyPressed(GLFW_KEY_Q)) moveDir.y -= 1.0f;
      if (inputManager->isKeyPressed(GLFW_KEY_E)) moveDir.y += 1.0f;
      
      // Apply movement
      if (glm::dot(moveDir, moveDir) > 0.0f)
      {
        glm::vec3 currentPos = camera->getPosition();
        moveDir = glm::normalize(moveDir) * moveSpeed * deltaTime;
        
        glm::vec3 forward = glm::vec3(sin(camera->getRotation().y), 0.0f, cos(camera->getRotation().y));
        glm::vec3 right = glm::vec3(cos(camera->getRotation().y), 0.0f, -sin(camera->getRotation().y));
        glm::vec3 up = glm::vec3(0.0f, -1.0f, 0.0f);
        
        currentPos += forward * moveDir.z + right * moveDir.x + up * moveDir.y;
        camera->setPosition(currentPos);
      }
      
      // Mouse look (hold right mouse button)
      if (inputManager->isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT))
      {
        glm::vec2 mouseDelta = inputManager->getMouseDelta();
        glm::vec3 rotation = camera->getRotation();
        rotation.y += mouseDelta.x * lookSpeed * deltaTime;
        rotation.x -= mouseDelta.y * lookSpeed * deltaTime;
        
        // Clamp pitch
        rotation.x = glm::clamp(rotation.x, -1.5f, 1.5f);
        
        camera->setRotation(rotation);
      }
      
      // Reset camera position
      if (inputManager->isKeyJustPressed(GLFW_KEY_R))
      {
        camera->setViewTarget(glm::vec3(0.0f, 0.0f, -3.0f), glm::vec3(0.0f, 0.0f, 0.0f));
      }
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
} // namespace VexEngine