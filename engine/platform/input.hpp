#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <array>

namespace GameEngine::Platform
{

/**
 * @brief Keyboard key codes (matching GLFW)
 */
enum class Key : int
{
    W = GLFW_KEY_W,
    A = GLFW_KEY_A,
    S = GLFW_KEY_S,
    D = GLFW_KEY_D,
    Space = GLFW_KEY_SPACE,
    LeftShift = GLFW_KEY_LEFT_SHIFT,
    LeftControl = GLFW_KEY_LEFT_CONTROL,
    Escape = GLFW_KEY_ESCAPE,
    Q = GLFW_KEY_Q,
    E = GLFW_KEY_E,
    F = GLFW_KEY_F,
    R = GLFW_KEY_R,
    Tab = GLFW_KEY_TAB,
    Key1 = GLFW_KEY_1,
    Key2 = GLFW_KEY_2,
    Key3 = GLFW_KEY_3,
};

/**
 * @brief Mouse button codes
 */
enum class MouseButton : int
{
    Left = GLFW_MOUSE_BUTTON_LEFT,
    Right = GLFW_MOUSE_BUTTON_RIGHT,
    Middle = GLFW_MOUSE_BUTTON_MIDDLE,
};

/**
 * @brief Input system for keyboard and mouse.
 *
 * Polls GLFW for input state each frame. Provides:
 * - Key down/up/pressed state
 * - Mouse position and delta
 * - Mouse button state
 * - Mouse capture (for FPS camera)
 */
class Input
{
  public:
    /**
     * @brief Initializes input system for a window.
     * @param window GLFW window to capture input from.
     */
    explicit Input(GLFWwindow* window);

    /**
     * @brief Updates input state. Call once per frame BEFORE processing input.
     */
    void update();

    // ===== KEYBOARD =====

    /**
     * @brief Check if key is currently held down.
     */
    bool isKeyDown(Key key) const;

    /**
     * @brief Check if key was just pressed this frame.
     */
    bool isKeyPressed(Key key) const;

    /**
     * @brief Check if key was just released this frame.
     */
    bool isKeyReleased(Key key) const;

    // ===== MOUSE =====

    /**
     * @brief Get current mouse position in window coordinates.
     */
    glm::vec2 getMousePosition() const { return m_mousePosition; }

    /**
     * @brief Get mouse movement since last frame.
     */
    glm::vec2 getMouseDelta() const { return m_mouseDelta; }

    /**
     * @brief Check if mouse button is held down.
     */
    bool isMouseButtonDown(MouseButton button) const;

    /**
     * @brief Check if mouse button was just pressed this frame.
     */
    bool isMouseButtonPressed(MouseButton button) const;

    // ===== MOUSE CAPTURE =====

    /**
     * @brief Lock mouse to window center (for FPS camera).
     */
    void captureMouse();

    /**
     * @brief Release mouse cursor.
     */
    void releaseMouse();

    /**
     * @brief Toggle mouse capture state.
     */
    void toggleMouseCapture();

    /**
     * @brief Check if mouse is currently captured.
     */
    bool isMouseCaptured() const { return m_mouseCaptured; }

  private:
    GLFWwindow* m_window;

    // Keyboard state
    std::array<bool, GLFW_KEY_LAST + 1> m_keysCurrent{};
    std::array<bool, GLFW_KEY_LAST + 1> m_keysPrevious{};

    // Mouse state
    glm::vec2 m_mousePosition{0.0f};
    glm::vec2 m_mousePrevious{0.0f};
    glm::vec2 m_mouseDelta{0.0f};

    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> m_mouseButtonsCurrent{};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> m_mouseButtonsPrevious{};

    bool m_mouseCaptured = false;
    bool m_firstMouseUpdate = true;
};

} // namespace GameEngine::Platform
