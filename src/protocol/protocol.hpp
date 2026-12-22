#pragma once

#include <cstdint>

enum class MessageTag : uint8_t {
    Write,
    Read,
    EOS, // end of stream
    Ack,
    Event,
};

enum class WriteTag : uint8_t {
    Create,
    SetProperty,
    Unset,
    Append,
    Insert,
    Remove,
};

enum class AckTag : uint8_t {
    Created,
    Value,
    Applied,
    Failed,
};

enum class ElementKind : uint16_t {
    Div,
    Text,
    Image,
    Svg,
};

enum class IdTag : uint8_t {
    Known,
    Unknown,
};

enum class OperandTag : uint8_t {
    Integer,
    Float,
    Size,
    String,
};

enum class Failure : uint8_t {
    NotText,
    LeafParent,
    UnknownNode,
};

enum class Property : uint16_t {
    Position,
    Display,
    Width,
    MinWidth,
    MaxWidth,
    Height,
    MinHeight,
    MaxHeight,
    AspectRatio,
    Top,
    Right,
    Bottom,
    Left,
    FlexDirection,
    JustifyContent,
    AlignItems,
    FlexWrap,
    AlignContent,
    AlignSelf,
    JustifyItems,
    JustifySelf,
    Overflow,
    Translate,
    Rotate,
    Scale,
    TransformOrigin,
    Opacity,
    Transform,
    PointerEvents,
    TextOverflow,
    TextAlign,
    FlexGrow,
    FlexGap,
    FlexShrink,
    GridTemplateColumns,
    GridTemplateRows,
    GridColumnGap,
    GridRowGap,
    GridColumn,
    GridRow,
    CornerRadius,
    CornerRadiusTopLeft,
    CornerRadiusTopRight,
    CornerRadiusBottomRight,
    CornerRadiusBottomLeft,
    BorderWidth,
    BorderTopWidth,
    BorderRightWidth,
    BorderBottomWidth,
    BorderLeftWidth,
    BorderColor,
    BorderStyle,
    ShadowOffsetX,
    ShadowOffsetY,
    ShadowBlur,
    ShadowSpread,
    ShadowColor,
    ShadowInset,
    Padding,
    PaddingTop,
    PaddingRight,
    PaddingBottom,
    PaddingLeft,
    Margin,
    MarginTop,
    MarginRight,
    MarginBottom,
    MarginLeft,
    ZIndex,
    BackgroundColor,
    Color,
    Font,
    FontSize,
    LineHeight,
    WhiteSpace,
    WordBreak,
    Text,
    Source,
    AnimateWidth,
    AnimateHeight,
    AnimateTranslate,
    AnimateOpacity,
    AnimateBackgroundColor,
    AnimateColor,
    ComputedX,
    ComputedY,
    ComputedWidth,
    ComputedHeight,
    ScrollOffset,
};
