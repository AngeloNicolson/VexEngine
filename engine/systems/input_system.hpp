#pragma once

#include "core/system_manager.hpp"
#include <glm/glm.hpp>

namespace WildCore_Engine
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
      void handleEntityInput(float deltaTime);
    };
  } // namespace Systems
} // namespace WildCore_Engine