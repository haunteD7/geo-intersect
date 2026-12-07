#pragma once

#include <cstdint>
#include <variant>

enum class InputAction
{
    Unknown,
    Release,
    Press,
    Repeat
};

enum class Key
{
    Unknown,
    Space,
    Apostrophe,
    Comma,
    Minus,
    Period,
    Slash,
    Num0,
    Num1,
    Num2,
    Num3,
    Num4,
    Num5,
    Num6,
    Num7,
    Num8,
    Num9,
    Semicolon,
    Equal,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    LeftBracket,
    Backslash,
    RightBracket,
    GraveAccent,
    World1,
    World2,
    Escape,
    Enter,
    Tab,
    Backspace,
    Insert,
    Delete,
    Right,
    Left,
    Down,
    Up,
    PageUp,
    PageDown,
    Home,
    End,
    CapsLock,
    ScrollLock,
    NumLock,
    PrintScreen,
    Pause,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    F13,
    F14,
    F15,
    F16,
    F17,
    F18,
    F19,
    F20,
    F21,
    F22,
    F23,
    F24,
    F25,
    Keypad0,
    Keypad1,
    Keypad2,
    Keypad3,
    Keypad4,
    Keypad5,
    Keypad6,
    Keypad7,
    Keypad8,
    Keypad9,
    KeypadDecimal,
    KeypadDivide,
    KeypadMultiply,
    KeypadSubtract,
    KeypadAdd,
    KeypadEnter,
    KeypadEqual,
    LeftShift,
    LeftControl,
    LeftAlt,
    LeftSuper,
    RightShift,
    RightControl,
    RightAlt,
    RightSuper,
    Menu
};

enum class MouseButton
{
    Unknown,
    Left,
    Right,
    Middle,
    Button4,
    Button5,
    Button6,
    Button7,
    Button8
};

enum class Modifiers : std::uint8_t
{
    None = 0,
    Shift = 1 << 0,
    Control = 1 << 1,
    Alt = 1 << 2,
    Super = 1 << 3,
    CapsLock = 1 << 4,
    NumLock = 1 << 5
};

constexpr Modifiers operator|(Modifiers left, Modifiers right) noexcept
{
    return static_cast<Modifiers>(static_cast<std::uint8_t>(left) | static_cast<std::uint8_t>(right));
}

constexpr bool has_modifier(Modifiers modifiers, Modifiers modifier) noexcept
{
    return (static_cast<std::uint8_t>(modifiers) & static_cast<std::uint8_t>(modifier)) != 0;
}

struct WindowResizeEvent
{
    int width;
    int height;
};

struct WindowCloseEvent
{
};

struct MouseMoveEvent
{
    double x;
    double y;
};

struct MouseButtonEvent
{
    MouseButton button;
    InputAction action;
    Modifiers modifiers;
};

struct MouseScrollEvent
{
    double x_offset;
    double y_offset;
};

struct KeyEvent
{
    Key key;
    InputAction action;
    Modifiers modifiers;
};

using Event = std::variant<
    WindowResizeEvent,
    WindowCloseEvent,
    MouseMoveEvent,
    MouseButtonEvent,
    MouseScrollEvent,
    KeyEvent>;