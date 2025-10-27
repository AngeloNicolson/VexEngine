#pragma once

#include "platform/window.hpp"
#include <glm/glm.hpp>
#include <unordered_map>

namespace GameEngine
{
  namespace Input
  {
    class InputManager
    {
    public:
      InputManager(Platform::VulkanWindow& window);
      ~InputManager() = default;

      // Delete copy constructors
      InputManager(const InputManager&) = delete;
      InputManager& operator=(const InputManager&) = delete;

      // Keyboard input
      bool isKeyPressed(int key) const;
      bool isKeyJustPressed(int key) const;
      bool isKeyJustReleased(int key) const;

      // Mouse input  
      glm::vec2 getMousePosition() const { return mousePosition; }
      glm::vec2 getMouseDelta() const { return mouseDelta; }
      bool isMouseButtonPressed(int button) const;
      
      // Scroll wheel input
      glm::vec2 getScrollDelta() const { return scrollDelta; }
      
      // Update input state (call once per frame)
      void update();

      // Reset mouse delta (useful when capturing mouse)
      void resetMouseDelta() { mouseDelta = glm::vec2(0.0f); firstMouse = true; }
      
      // Reset scroll delta (call after reading scroll in frame)
      void resetScrollDelta() { scrollDelta = glm::vec2(0.0f); }

    private:
      // Callbacks for GLFW
      static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
      static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
      static void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos);
      static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

      Platform::VulkanWindow& window;
      
      // Keyboard state
      std::unordered_map<int, bool> keyStates;
      std::unordered_map<int, bool> previousKeyStates;
      
      // Mouse state
      glm::vec2 mousePosition{0.0f};
      glm::vec2 lastMousePosition{0.0f};
      glm::vec2 mouseDelta{0.0f};
      std::unordered_map<int, bool> mouseButtonStates;
      bool firstMouse = true;
      
      // Scroll wheel state
      glm::vec2 scrollDelta{0.0f};

      // Static instance pointer for callbacks
      static InputManager* instance;
    };
  } // namespace Input
} // namespace GameEngine