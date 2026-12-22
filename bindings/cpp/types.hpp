#pragma once

#include <algorithm>
#include <butterfly.h>
#include <simd/simd.h>
#include <string>
#include <utility>
#include <variant>

namespace gui {
    enum class Unit {
        Px = BF_UNIT_PX,
        Percent = BF_UNIT_PERCENT,
        Auto = BF_UNIT_AUTO,
        Pt = BF_UNIT_PT,
        Fr = BF_UNIT_FR,
        MinContent = BF_UNIT_MIN_CONTENT,
        MaxContent = BF_UNIT_MAX_CONTENT,
        FitContent = BF_UNIT_FIT_CONTENT,
    };

    struct Size {
        float value{0};
        Unit unit{Unit::Px};

        static Size px(float value) { return {value, Unit::Px}; }
        static Size pt(float value) { return {value, Unit::Pt}; }
        static Size percent(float value) { return {std::clamp(value, 0.0f, 1.0f), Unit::Percent}; }
        static Size autoSize() { return {0, Unit::Auto}; }
        static Size fr(float value) { return {value, Unit::Fr}; }
        static Size minContent() { return {0, Unit::MinContent}; }
        static Size maxContent() { return {0, Unit::MaxContent}; }
        static Size fitContent() { return {0, Unit::FitContent}; }
    };

    enum class Position {
        Absolute = BF_POSITION_ABSOLUTE,
        Fixed = BF_POSITION_FIXED,
        Static = BF_POSITION_STATIC,
        Relative = BF_POSITION_RELATIVE,
        Sticky = BF_POSITION_STICKY,
    };

    enum class Display {
        Block = BF_DISPLAY_BLOCK,
        Inline = BF_DISPLAY_INLINE,
        Flex = BF_DISPLAY_FLEX,
        Grid = BF_DISPLAY_GRID,
        None = BF_DISPLAY_NONE,
    };

    enum class FlexDirection {
        Row = BF_FLEX_DIRECTION_ROW,
        Col = BF_FLEX_DIRECTION_COL,
        RowReverse = BF_FLEX_DIRECTION_ROW_REVERSE,
        ColReverse = BF_FLEX_DIRECTION_COL_REVERSE,
    };

    enum class JustifyContent {
        FlexStart = BF_JUSTIFY_CONTENT_FLEX_START,
        FlexEnd = BF_JUSTIFY_CONTENT_FLEX_END,
        Center = BF_JUSTIFY_CONTENT_CENTER,
        SpaceBetween = BF_JUSTIFY_CONTENT_SPACE_BETWEEN,
        SpaceAround = BF_JUSTIFY_CONTENT_SPACE_AROUND,
        SpaceEvenly = BF_JUSTIFY_CONTENT_SPACE_EVENLY,
        Normal = BF_JUSTIFY_CONTENT_NORMAL,
        Stretch = BF_JUSTIFY_CONTENT_STRETCH,
        Start = BF_JUSTIFY_CONTENT_START,
        End = BF_JUSTIFY_CONTENT_END,
    };

    enum class AlignItems {
        Stretch = BF_ALIGN_ITEMS_STRETCH,
        FlexStart = BF_ALIGN_ITEMS_FLEX_START,
        FlexEnd = BF_ALIGN_ITEMS_FLEX_END,
        Center = BF_ALIGN_ITEMS_CENTER,
    };

    enum class FlexWrap {
        NoWrap = BF_FLEX_WRAP_NO_WRAP,
        Wrap = BF_FLEX_WRAP_WRAP,
        WrapReverse = BF_FLEX_WRAP_WRAP_REVERSE,
    };

    enum class AlignContent {
        Stretch = BF_ALIGN_CONTENT_STRETCH,
        FlexStart = BF_ALIGN_CONTENT_FLEX_START,
        FlexEnd = BF_ALIGN_CONTENT_FLEX_END,
        Center = BF_ALIGN_CONTENT_CENTER,
        SpaceBetween = BF_ALIGN_CONTENT_SPACE_BETWEEN,
        SpaceAround = BF_ALIGN_CONTENT_SPACE_AROUND,
        SpaceEvenly = BF_ALIGN_CONTENT_SPACE_EVENLY,
        Normal = BF_ALIGN_CONTENT_NORMAL,
        Start = BF_ALIGN_CONTENT_START,
        End = BF_ALIGN_CONTENT_END,
    };

    enum class AlignSelf {
        Auto = BF_ALIGN_SELF_AUTO,
        Stretch = BF_ALIGN_SELF_STRETCH,
        FlexStart = BF_ALIGN_SELF_FLEX_START,
        FlexEnd = BF_ALIGN_SELF_FLEX_END,
        Center = BF_ALIGN_SELF_CENTER,
    };

    enum class JustifyItems {
        Stretch = BF_JUSTIFY_ITEMS_STRETCH,
        Start = BF_JUSTIFY_ITEMS_START,
        End = BF_JUSTIFY_ITEMS_END,
        Center = BF_JUSTIFY_ITEMS_CENTER,
    };

    enum class JustifySelf {
        Auto = BF_JUSTIFY_SELF_AUTO,
        Stretch = BF_JUSTIFY_SELF_STRETCH,
        Start = BF_JUSTIFY_SELF_START,
        End = BF_JUSTIFY_SELF_END,
        Center = BF_JUSTIFY_SELF_CENTER,
    };

    enum class Overflow {
        Visible = BF_OVERFLOW_VISIBLE,
        Hidden = BF_OVERFLOW_HIDDEN,
        Scroll = BF_OVERFLOW_SCROLL,
    };

    enum class PointerEvents {
        Auto = BF_POINTER_EVENTS_AUTO,
        None = BF_POINTER_EVENTS_NONE,
    };

    enum class WhiteSpace {
        Normal = BF_WHITE_SPACE_NORMAL,
        NoWrap = BF_WHITE_SPACE_NO_WRAP,
        Pre = BF_WHITE_SPACE_PRE,
        PreWrap = BF_WHITE_SPACE_PRE_WRAP,
    };

    enum class WordBreak {
        Normal = BF_WORD_BREAK_NORMAL,
        BreakAll = BF_WORD_BREAK_BREAK_ALL,
    };

    enum class TextAlign {
        Start = BF_TEXT_ALIGN_START,
        Left = BF_TEXT_ALIGN_LEFT,
        Center = BF_TEXT_ALIGN_CENTER,
        Right = BF_TEXT_ALIGN_RIGHT,
    };

    struct TextOverflow {
        enum class Mode {
            Clip = BF_TEXT_OVERFLOW_CLIP,
            Ellipsis = BF_TEXT_OVERFLOW_ELLIPSIS,
            Custom = BF_TEXT_OVERFLOW_CUSTOM,
        };

        Mode mode{Mode::Clip};
        std::string ending{};

        static TextOverflow clip() { return {}; }
        static TextOverflow ellipsis() { return {Mode::Ellipsis, "\xE2\x80\xA6"}; }
        static TextOverflow custom(std::string ending) { return {Mode::Custom, std::move(ending)}; }
    };

    enum class BorderStyle {
        Solid = BF_BORDER_STYLE_SOLID,
        Dashed = BF_BORDER_STYLE_DASHED,
        Dotted = BF_BORDER_STYLE_DOTTED,
        Double = BF_BORDER_STYLE_DOUBLE,
    };

    struct GridPlacement {
        int colStart{0};
        int colEnd{0};
        int rowStart{0};
        int rowEnd{0};
    };

    enum class Easing {
        Linear = BF_EASING_LINEAR,
        EaseInQuad = BF_EASING_EASE_IN_QUAD,
        EaseOutQuad = BF_EASING_EASE_OUT_QUAD,
        EaseInOutQuad = BF_EASING_EASE_IN_OUT_QUAD,
    };

    enum class EventType {
        MouseDown = BF_EVENT_MOUSE_DOWN,
        MouseUp = BF_EVENT_MOUSE_UP,
        MouseMove = BF_EVENT_MOUSE_MOVE,
        MouseDrag = BF_EVENT_MOUSE_DRAG,
        MouseEnter = BF_EVENT_MOUSE_ENTER,
        MouseLeave = BF_EVENT_MOUSE_LEAVE,
        Click = BF_EVENT_CLICK,
        KeyDown = BF_EVENT_KEY_DOWN,
        KeyUp = BF_EVENT_KEY_UP,
        Focus = BF_EVENT_FOCUS,
        Blur = BF_EVENT_BLUR,
        ScrollWheel = BF_EVENT_SCROLL_WHEEL,
    };

    enum class MouseButton {
        None = BF_MOUSE_BUTTON_NONE,
        Left = BF_MOUSE_BUTTON_LEFT,
        Middle = BF_MOUSE_BUTTON_MIDDLE,
        Right = BF_MOUSE_BUTTON_RIGHT,
    };

    using Modifiers = BFModifiers;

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

    struct Event {
        EventType type;
        std::variant<MousePayload, KeyboardPayload, ScrollPayload, FocusPayload> payload;
        bool propagationStopped{false};

        void stopPropagation() { propagationStopped = true; }

        template <EventType E>
        const auto& get() const {
            if constexpr (E == EventType::KeyDown || E == EventType::KeyUp) {
                return std::get<KeyboardPayload>(payload);
            } else if constexpr (E == EventType::ScrollWheel) {
                return std::get<ScrollPayload>(payload);
            } else if constexpr (E == EventType::Focus || E == EventType::Blur) {
                return std::get<FocusPayload>(payload);
            } else {
                return std::get<MousePayload>(payload);
            }
        }
    };
}
