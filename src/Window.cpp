#include "Window.h"

#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

#include <utility>

namespace
{
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

InputAction input_action_from_glfw(int action)
{
    switch (action)
    {
    case GLFW_RELEASE:
        return InputAction::Release;
    case GLFW_PRESS:
        return InputAction::Press;
    case GLFW_REPEAT:
        return InputAction::Repeat;
    default:
        return InputAction::Unknown;
    }
}

Modifiers modifiers_from_glfw(int modifiers)
{
    Modifiers result = Modifiers::None;
    if (modifiers & GLFW_MOD_SHIFT)
        result = result | Modifiers::Shift;
    if (modifiers & GLFW_MOD_CONTROL)
        result = result | Modifiers::Control;
    if (modifiers & GLFW_MOD_ALT)
        result = result | Modifiers::Alt;
    if (modifiers & GLFW_MOD_SUPER)
        result = result | Modifiers::Super;
    if (modifiers & GLFW_MOD_CAPS_LOCK)
        result = result | Modifiers::CapsLock;
    if (modifiers & GLFW_MOD_NUM_LOCK)
        result = result | Modifiers::NumLock;
    return result;
}

Key key_from_glfw(int key)
{
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
    {
        return static_cast<Key>(static_cast<int>(Key::Num0) + key - GLFW_KEY_0);
    }
    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
    {
        return static_cast<Key>(static_cast<int>(Key::A) + key - GLFW_KEY_A);
    }
    if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F25)
    {
        return static_cast<Key>(static_cast<int>(Key::F1) + key - GLFW_KEY_F1);
    }
    if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9)
    {
        return static_cast<Key>(static_cast<int>(Key::Keypad0) + key - GLFW_KEY_KP_0);
    }

    switch (key)
    {
    case GLFW_KEY_SPACE: return Key::Space;
    case GLFW_KEY_APOSTROPHE: return Key::Apostrophe;
    case GLFW_KEY_COMMA: return Key::Comma;
    case GLFW_KEY_MINUS: return Key::Minus;
    case GLFW_KEY_PERIOD: return Key::Period;
    case GLFW_KEY_SLASH: return Key::Slash;
    case GLFW_KEY_SEMICOLON: return Key::Semicolon;
    case GLFW_KEY_EQUAL: return Key::Equal;
    case GLFW_KEY_LEFT_BRACKET: return Key::LeftBracket;
    case GLFW_KEY_BACKSLASH: return Key::Backslash;
    case GLFW_KEY_RIGHT_BRACKET: return Key::RightBracket;
    case GLFW_KEY_GRAVE_ACCENT: return Key::GraveAccent;
    case GLFW_KEY_WORLD_1: return Key::World1;
    case GLFW_KEY_WORLD_2: return Key::World2;
    case GLFW_KEY_ESCAPE: return Key::Escape;
    case GLFW_KEY_ENTER: return Key::Enter;
    case GLFW_KEY_TAB: return Key::Tab;
    case GLFW_KEY_BACKSPACE: return Key::Backspace;
    case GLFW_KEY_INSERT: return Key::Insert;
    case GLFW_KEY_DELETE: return Key::Delete;
    case GLFW_KEY_RIGHT: return Key::Right;
    case GLFW_KEY_LEFT: return Key::Left;
    case GLFW_KEY_DOWN: return Key::Down;
    case GLFW_KEY_UP: return Key::Up;
    case GLFW_KEY_PAGE_UP: return Key::PageUp;
    case GLFW_KEY_PAGE_DOWN: return Key::PageDown;
    case GLFW_KEY_HOME: return Key::Home;
    case GLFW_KEY_END: return Key::End;
    case GLFW_KEY_CAPS_LOCK: return Key::CapsLock;
    case GLFW_KEY_SCROLL_LOCK: return Key::ScrollLock;
    case GLFW_KEY_NUM_LOCK: return Key::NumLock;
    case GLFW_KEY_PRINT_SCREEN: return Key::PrintScreen;
    case GLFW_KEY_PAUSE: return Key::Pause;
    case GLFW_KEY_KP_DECIMAL: return Key::KeypadDecimal;
    case GLFW_KEY_KP_DIVIDE: return Key::KeypadDivide;
    case GLFW_KEY_KP_MULTIPLY: return Key::KeypadMultiply;
    case GLFW_KEY_KP_SUBTRACT: return Key::KeypadSubtract;
    case GLFW_KEY_KP_ADD: return Key::KeypadAdd;
    case GLFW_KEY_KP_ENTER: return Key::KeypadEnter;
    case GLFW_KEY_KP_EQUAL: return Key::KeypadEqual;
    case GLFW_KEY_LEFT_SHIFT: return Key::LeftShift;
    case GLFW_KEY_LEFT_CONTROL: return Key::LeftControl;
    case GLFW_KEY_LEFT_ALT: return Key::LeftAlt;
    case GLFW_KEY_LEFT_SUPER: return Key::LeftSuper;
    case GLFW_KEY_RIGHT_SHIFT: return Key::RightShift;
    case GLFW_KEY_RIGHT_CONTROL: return Key::RightControl;
    case GLFW_KEY_RIGHT_ALT: return Key::RightAlt;
    case GLFW_KEY_RIGHT_SUPER: return Key::RightSuper;
    case GLFW_KEY_MENU: return Key::Menu;
    default: return Key::Unknown;
    }
}

MouseButton mouse_button_from_glfw(int button)
{
    switch (button)
    {
    case GLFW_MOUSE_BUTTON_LEFT: return MouseButton::Left;
    case GLFW_MOUSE_BUTTON_RIGHT: return MouseButton::Right;
    case GLFW_MOUSE_BUTTON_MIDDLE: return MouseButton::Middle;
    case GLFW_MOUSE_BUTTON_4: return MouseButton::Button4;
    case GLFW_MOUSE_BUTTON_5: return MouseButton::Button5;
    case GLFW_MOUSE_BUTTON_6: return MouseButton::Button6;
    case GLFW_MOUSE_BUTTON_7: return MouseButton::Button7;
    case GLFW_MOUSE_BUTTON_8: return MouseButton::Button8;
    default: return MouseButton::Unknown;
    }
}

template <typename Input, std::size_t Size>
bool input_state(const std::array<bool, Size> &states, Input input)
{
    const auto index = static_cast<std::size_t>(input);
    return index > 0 && index < states.size() && states[index];
}

template <typename Input, std::size_t Size>
void update_input_state(std::array<bool, Size> &states, Input input, InputAction action)
{
    const auto index = static_cast<std::size_t>(input);
    if (index == 0 || index >= states.size())
    {
        return;
    }

    if (action == InputAction::Press || action == InputAction::Repeat)
    {
        states[index] = true;
    }
    else if (action == InputAction::Release)
    {
        states[index] = false;
    }
}
}

Window::Window()
{
    if (!glfwInit())
    {
        spdlog::error("Failed to initialize GLFW");
        return;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

    initialized_ = true;
    window_ = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "GeoIntersect - Cone and Frustum", nullptr, nullptr);
    if (!window_)
    {
        spdlog::error("Failed to create GLFW window");
        return;
    }
    
    glfwMakeContextCurrent(window_);
    glfwSetWindowUserPointer(window_, this);
    double cursor_x = 0.0;
    double cursor_y = 0.0;
    glfwGetCursorPos(window_, &cursor_x, &cursor_y);
    cursor_pos_ = {static_cast<float>(cursor_x), static_cast<float>(cursor_y)};
    cursor_prev_pos_ = cursor_pos_;
    glfwSetFramebufferSizeCallback(window_, framebuffer_size_callback);
    glfwSetWindowCloseCallback(window_, close_callback);
    glfwSetCursorPosCallback(window_, cursor_position_callback);
    glfwSetMouseButtonCallback(window_, mouse_button_callback);
    glfwSetScrollCallback(window_, scroll_callback);
    glfwSetKeyCallback(window_, key_callback);

    glfwSwapInterval(1);
}

Window::~Window()
{
    if (window_)
    {
        glfwDestroyWindow(window_);
    }
    if (initialized_)
    {
        glfwTerminate();
    }
}

bool Window::is_valid() const noexcept
{
    return window_ != nullptr;
}

bool Window::should_close() const noexcept
{
    return !window_ || glfwWindowShouldClose(window_);
}

void Window::set_should_close(bool should_close) const noexcept
{
    if (window_)
    {
        glfwSetWindowShouldClose(window_, should_close);
    }
}

double Window::time() const
{
    return glfwGetTime();
}

void Window::swap_buffers() const
{
    glfwSwapBuffers(window_);
}

void Window::poll_events() const
{
    glfwPollEvents();
}

bool Window::poll_event(Event &event)
{
    if (events_.empty())
    {
        return false;
    }

    event = std::move(events_.front());
    events_.pop();
    return true;
}

bool Window::is_key_pressed(Key key) const noexcept
{
    return input_state(key_states_, key);
}

bool Window::is_mouse_button_pressed(MouseButton button) const noexcept
{
    return input_state(mouse_button_states_, button);
}

glm::vec2 Window::get_cursor_pos() const noexcept
{
    return cursor_pos_;
}

glm::vec2 Window::get_cursor_prev_pos() const noexcept
{
    return cursor_prev_pos_;
}

void Window::framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->events_.emplace(WindowResizeEvent{width, height});
}

void Window::close_callback(GLFWwindow *window)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->events_.emplace(WindowCloseEvent{});
}

void Window::cursor_position_callback(GLFWwindow *window, double x, double y)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->cursor_prev_pos_ = self->cursor_pos_;
    self->cursor_pos_ = {static_cast<float>(x), static_cast<float>(y)};
    self->events_.emplace(MouseMoveEvent{self->cursor_pos_.x, self->cursor_pos_.y});
}

void Window::mouse_button_callback(GLFWwindow *window, int button, int action, int modifiers)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    const auto mapped_button = mouse_button_from_glfw(button);
    const auto mapped_action = input_action_from_glfw(action);
    update_input_state(self->mouse_button_states_, mapped_button, mapped_action);
    self->events_.emplace(MouseButtonEvent{
        mapped_button,
        mapped_action,
        modifiers_from_glfw(modifiers)});
}

void Window::scroll_callback(GLFWwindow *window, double x_offset, double y_offset)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->events_.emplace(MouseScrollEvent{static_cast<float>(x_offset), static_cast<float>(y_offset)});
}

void Window::key_callback(GLFWwindow *window, int key, int, int action, int modifiers)
{
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    const auto mapped_key = key_from_glfw(key);
    const auto mapped_action = input_action_from_glfw(action);
    update_input_state(self->key_states_, mapped_key, mapped_action);
    self->events_.emplace(KeyEvent{
        mapped_key,
        mapped_action,
        modifiers_from_glfw(modifiers)});
}

GLFWwindow *Window::get_impl() const noexcept { return window_; }