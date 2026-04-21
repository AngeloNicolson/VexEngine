#include "input.hpp"

namespace GameEngine::Platform
{

Input::Input(GLFWwindow* window)
    : m_window(window)
{
    // Initialize all keys/buttons to not pressed
    m_keysCurrent.fill(false);
    m_keysPrevious.fill(false);
    m_mouseButtonsCurrent.fill(false);
    m_mouseButtonsPrevious.fill(false);

    // Get initial mouse position
    double x, y;
    glfwGetCursorPos(m_window, &x, &y);
    m_mousePosition = glm::vec2(static_cast<float>(x), static_cast<float>(y));
    m_mousePrevious = m_mousePosition;
}

void Input::update()
{
    // Store previous state
    m_keysPrevious = m_keysCurrent;
    m_mouseButtonsPrevious = m_mouseButtonsCurrent;
    m_mousePrevious = m_mousePosition;

    // Poll keyboard state for common keys
    auto pollKey = [this](int key) {
        m_keysCurrent[key] = glfwGetKey(m_window, key) == GLFW_PRESS;
    };

    pollKey(GLFW_KEY_W);
    pollKey(GLFW_KEY_A);
    pollKey(GLFW_KEY_S);
    pollKey(GLFW_KEY_D);
    pollKey(GLFW_KEY_SPACE);
    pollKey(GLFW_KEY_LEFT_SHIFT);
    pollKey(GLFW_KEY_LEFT_CONTROL);
    pollKey(GLFW_KEY_ESCAPE);
    pollKey(GLFW_KEY_Q);
    pollKey(GLFW_KEY_E);
    pollKey(GLFW_KEY_F);
    pollKey(GLFW_KEY_R);
    pollKey(GLFW_KEY_TAB);
    pollKey(GLFW_KEY_1);
    pollKey(GLFW_KEY_2);
    pollKey(GLFW_KEY_3);

    // Poll mouse buttons
    m_mouseButtonsCurrent[GLFW_MOUSE_BUTTON_LEFT] =
        glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    m_mouseButtonsCurrent[GLFW_MOUSE_BUTTON_RIGHT] =
        glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    m_mouseButtonsCurrent[GLFW_MOUSE_BUTTON_MIDDLE] =
        glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;

    // Poll mouse position
    double x, y;
    glfwGetCursorPos(m_window, &x, &y);
    m_mousePosition = glm::vec2(static_cast<float>(x), static_cast<float>(y));

    // Calculate delta
    if (m_firstMouseUpdate)
    {
        m_mouseDelta = glm::vec2(0.0f);
        m_firstMouseUpdate = false;
    }
    else
    {
        m_mouseDelta = m_mousePosition - m_mousePrevious;
    }
}

// ===== KEYBOARD =====

bool Input::isKeyDown(Key key) const
{
    int k = static_cast<int>(key);
    if (k < 0 || k > GLFW_KEY_LAST) return false;
    return m_keysCurrent[k];
}

bool Input::isKeyPressed(Key key) const
{
    int k = static_cast<int>(key);
    if (k < 0 || k > GLFW_KEY_LAST) return false;
    return m_keysCurrent[k] && !m_keysPrevious[k];
}

bool Input::isKeyReleased(Key key) const
{
    int k = static_cast<int>(key);
    if (k < 0 || k > GLFW_KEY_LAST) return false;
    return !m_keysCurrent[k] && m_keysPrevious[k];
}

// ===== MOUSE BUTTONS =====

bool Input::isMouseButtonDown(MouseButton button) const
{
    int b = static_cast<int>(button);
    if (b < 0 || b > GLFW_MOUSE_BUTTON_LAST) return false;
    return m_mouseButtonsCurrent[b];
}

bool Input::isMouseButtonPressed(MouseButton button) const
{
    int b = static_cast<int>(button);
    if (b < 0 || b > GLFW_MOUSE_BUTTON_LAST) return false;
    return m_mouseButtonsCurrent[b] && !m_mouseButtonsPrevious[b];
}

// ===== MOUSE CAPTURE =====

void Input::captureMouse()
{
    if (!m_mouseCaptured)
    {
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        m_mouseCaptured = true;
        m_firstMouseUpdate = true; // Reset to avoid jump
    }
}

void Input::releaseMouse()
{
    if (m_mouseCaptured)
    {
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        m_mouseCaptured = false;
    }
}

void Input::toggleMouseCapture()
{
    if (m_mouseCaptured)
    {
        releaseMouse();
    }
    else
    {
        captureMouse();
    }
}

} // namespace GameEngine::Platform
