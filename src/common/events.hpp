#pragma once

#include <cstdint>
#include <simd/simd.h>
#include <variant>

namespace gui {
    enum class EventType : uint8_t {
        MouseDown,
        MouseUp,
        MouseMove,
        MouseDrag,
        MouseEnter,
        MouseLeave,
        Click,
        KeyDown,
        KeyUp,
        Focus,
        Blur,
        ScrollWheel
    };

    enum class MouseButton : uint8_t {
        None,
        Left,
        Middle,
        Right
    };

    struct Modifiers {
        bool shift = false;
        bool ctrl = false;
        bool alt = false;
        bool meta = false;
    };

    struct MousePayload {
        simd_float2 position;
        MouseButton button;
        Modifiers modifiers;
    };

    struct KeyboardPayload {
        int keyCode;
        Modifiers modifiers;
    };

    struct ScrollPayload {
        simd_float2 position;
        float dx;
        float dy;
        Modifiers modifiers;
    };

    struct FocusPayload {};

    using EventPayload = std::variant<MousePayload, KeyboardPayload, ScrollPayload, FocusPayload>;
}
