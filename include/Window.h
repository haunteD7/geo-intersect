#pragma once

#include "Event.h"

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <queue>

struct GLFWwindow;

class Window
{
public:
    Window();
    ~Window();

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    bool is_valid() const noexcept;
    bool should_close() const noexcept;
    void set_should_close(bool should_close) const noexcept;
    double time() const;
    void swap_buffers() const;
    void poll_events() const;
    bool poll_event(Event &event);
    bool is_key_pressed(Key key) const noexcept;
    bool is_mouse_button_pressed(MouseButton button) const noexcept;
    glm::dvec2 get_cursor_pos() const noexcept;
    glm::dvec2 get_cursor_prev_pos() const noexcept;

    GLFWwindow *get_impl() const noexcept;
private:
    static void framebuffer_size_callback(GLFWwindow *window, int width, int height);
    static void close_callback(GLFWwindow *window);
    static void cursor_position_callback(GLFWwindow *window, double x, double y);
    static void mouse_button_callback(GLFWwindow *window, int button, int action, int modifiers);
    static void scroll_callback(GLFWwindow *window, double x_offset, double y_offset);
    static void key_callback(GLFWwindow *window, int key, int scancode, int action, int modifiers);

    GLFWwindow *window_ = nullptr;
    bool initialized_ = false;
    std::queue<Event> events_;
    std::array<bool, static_cast<std::size_t>(Key::Menu) + 1> key_states_{};
    std::array<bool, static_cast<std::size_t>(MouseButton::Button8) + 1> mouse_button_states_{};
    glm::dvec2 cursor_pos_{0.0};
    glm::dvec2 cursor_prev_pos_{0.0};
};
