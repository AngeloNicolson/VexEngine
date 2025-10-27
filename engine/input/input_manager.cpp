#include "input_manager.hpp"
#include <GLFW/glfw3.h>

namespace GameEngine
{
  namespace Input
  {
    InputManager* InputManager::instance = nullptr;

    InputManager::InputManager(Platform::VulkanWindow& window) : window(window)
    {
      instance = this;
      
      // Set GLFW callbacks
      glfwSetKeyCallback(window.getNativeHandle(), keyCallback);
      glfwSetMouseButtonCallback(window.getNativeHandle(), mouseButtonCallback);
      glfwSetCursorPosCallback(window.getNativeHandle(), cursorPositionCallback);
      glfwSetScrollCallback(window.getNativeHandle(), scrollCallback);
      
      // Initialize mouse position
      double xpos, ypos;
      glfwGetCursorPos(window.getNativeHandle(), &xpos, &ypos);
      mousePosition = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
      lastMousePosition = mousePosition;
    }

    bool InputManager::isKeyPressed(int key) const
    {
      auto it = keyStates.find(key);
      return it != keyStates.end() && it->second;
    }

    bool InputManager::isKeyJustPressed(int key) const
    {
      auto currentIt = keyStates.find(key);
      auto previousIt = previousKeyStates.find(key);
      
      bool currentlyPressed = (currentIt != keyStates.end() && currentIt->second);
      bool previouslyPressed = (previousIt != previousKeyStates.end() && previousIt->second);
      
      return currentlyPressed && !previouslyPressed;
    }

    bool InputManager::isKeyJustReleased(int key) const
    {
      auto currentIt = keyStates.find(key);
      auto previousIt = previousKeyStates.find(key);
      
      bool currentlyPressed = (currentIt != keyStates.end() && currentIt->second);
      bool previouslyPressed = (previousIt != previousKeyStates.end() && previousIt->second);
      
      return !currentlyPressed && previouslyPressed;
    }

    bool InputManager::isMouseButtonPressed(int button) const
    {
      auto it = mouseButtonStates.find(button);
      return it != mouseButtonStates.end() && it->second;
    }

    void InputManager::update()
    {
      // Update previous key states
      previousKeyStates = keyStates;
      
      // Calculate mouse delta
      if (firstMouse)
      {
        lastMousePosition = mousePosition;
        firstMouse = false;
      }
      
      mouseDelta = mousePosition - lastMousePosition;
      lastMousePosition = mousePosition;
      
      // Note: scroll delta is reset at the beginning of the next frame by the caller
      // or it can be manually reset after reading
    }

    void InputManager::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
    {
      if (instance && key >= 0 && key < GLFW_KEY_LAST)
      {
        if (action == GLFW_PRESS)
        {
          instance->keyStates[key] = true;
        }
        else if (action == GLFW_RELEASE)
        {
          instance->keyStates[key] = false;
        }
      }
    }

    void InputManager::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
    {
      if (instance)
      {
        if (action == GLFW_PRESS)
        {
          instance->mouseButtonStates[button] = true;
        }
        else if (action == GLFW_RELEASE)
        {
          instance->mouseButtonStates[button] = false;
        }
      }
    }

    void InputManager::cursorPositionCallback(GLFWwindow* window, double xpos, double ypos)
    {
      if (instance)
      {
        instance->mousePosition = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
      }
    }

    void InputManager::scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
    {
      if (instance)
      {
        instance->scrollDelta += glm::vec2(static_cast<float>(xoffset), static_cast<float>(yoffset));
      }
    }
  } // namespace Input
} // namespace GameEngine