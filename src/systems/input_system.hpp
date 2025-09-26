#pragma once

#include "../core/system_manager.hpp"
#include <glm/glm.hpp>

namespace VexEngine
{
  namespace Systems
  {
    class InputSystem : public Core::System
    {
    public:
      InputSystem();
      ~InputSystem() override;
      
      // System interface
      void initialize(Core::Engine* engine) override;
      void update(float deltaTime) override;
      
      // Priority - input should be processed early
      int getPriority() const override { return -100; }
      
    private:
      void handleCameraInput(float deltaTime);
      void handleEntityInput(float deltaTime);
      
      // Movement settings
      float moveSpeed = 3.0f;
      float lookSpeed = 1.5f;
    };
  } // namespace Systems
} // namespace VexEngine