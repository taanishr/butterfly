#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BF_ELEMENT_DIV,
    BF_ELEMENT_TEXT,
    BF_ELEMENT_IMAGE,
    BF_ELEMENT_SVG,
} BFElementKind;

typedef enum {
    BF_NODE_KNOWN,
    BF_NODE_UNKNOWN,
} BFNodeIdTag;

typedef struct {
    BFNodeIdTag tag;
    uint64_t id;
} BFNodeId;

typedef enum {
    BF_PROPERTY_POSITION,
    BF_PROPERTY_DISPLAY,
    BF_PROPERTY_WIDTH,
    BF_PROPERTY_MIN_WIDTH,
    BF_PROPERTY_MAX_WIDTH,
    BF_PROPERTY_HEIGHT,
    BF_PROPERTY_MIN_HEIGHT,
    BF_PROPERTY_MAX_HEIGHT,
    BF_PROPERTY_ASPECT_RATIO,
    BF_PROPERTY_TOP,
    BF_PROPERTY_RIGHT,
    BF_PROPERTY_BOTTOM,
    BF_PROPERTY_LEFT,
    BF_PROPERTY_FLEX_DIRECTION,
    BF_PROPERTY_JUSTIFY_CONTENT,
    BF_PROPERTY_ALIGN_ITEMS,
    BF_PROPERTY_FLEX_WRAP,
    BF_PROPERTY_ALIGN_CONTENT,
    BF_PROPERTY_ALIGN_SELF,
    BF_PROPERTY_JUSTIFY_ITEMS,
    BF_PROPERTY_JUSTIFY_SELF,
    BF_PROPERTY_OVERFLOW,
    BF_PROPERTY_TRANSLATE,
    BF_PROPERTY_ROTATE,
    BF_PROPERTY_SCALE,
    BF_PROPERTY_TRANSFORM_ORIGIN,
    BF_PROPERTY_OPACITY,
    BF_PROPERTY_TRANSFORM,
    BF_PROPERTY_POINTER_EVENTS,
    BF_PROPERTY_TEXT_OVERFLOW,
    BF_PROPERTY_TEXT_ALIGN,
    BF_PROPERTY_FLEX_GROW,
    BF_PROPERTY_FLEX_GAP,
    BF_PROPERTY_FLEX_SHRINK,
    BF_PROPERTY_GRID_TEMPLATE_COLUMNS,
    BF_PROPERTY_GRID_TEMPLATE_ROWS,
    BF_PROPERTY_GRID_COLUMN_GAP,
    BF_PROPERTY_GRID_ROW_GAP,
    BF_PROPERTY_GRID_COLUMN,
    BF_PROPERTY_GRID_ROW,
    BF_PROPERTY_CORNER_RADIUS,
    BF_PROPERTY_CORNER_RADIUS_TOP_LEFT,
    BF_PROPERTY_CORNER_RADIUS_TOP_RIGHT,
    BF_PROPERTY_CORNER_RADIUS_BOTTOM_RIGHT,
    BF_PROPERTY_CORNER_RADIUS_BOTTOM_LEFT,
    BF_PROPERTY_BORDER_WIDTH,
    BF_PROPERTY_BORDER_TOP_WIDTH,
    BF_PROPERTY_BORDER_RIGHT_WIDTH,
    BF_PROPERTY_BORDER_BOTTOM_WIDTH,
    BF_PROPERTY_BORDER_LEFT_WIDTH,
    BF_PROPERTY_BORDER_COLOR,
    BF_PROPERTY_BORDER_STYLE,
    BF_PROPERTY_SHADOW_OFFSET_X,
    BF_PROPERTY_SHADOW_OFFSET_Y,
    BF_PROPERTY_SHADOW_BLUR,
    BF_PROPERTY_SHADOW_SPREAD,
    BF_PROPERTY_SHADOW_COLOR,
    BF_PROPERTY_SHADOW_INSET,
    BF_PROPERTY_PADDING,
    BF_PROPERTY_PADDING_TOP,
    BF_PROPERTY_PADDING_RIGHT,
    BF_PROPERTY_PADDING_BOTTOM,
    BF_PROPERTY_PADDING_LEFT,
    BF_PROPERTY_MARGIN,
    BF_PROPERTY_MARGIN_TOP,
    BF_PROPERTY_MARGIN_RIGHT,
    BF_PROPERTY_MARGIN_BOTTOM,
    BF_PROPERTY_MARGIN_LEFT,
    BF_PROPERTY_Z_INDEX,
    BF_PROPERTY_BACKGROUND_COLOR,
    BF_PROPERTY_COLOR,
    BF_PROPERTY_FONT,
    BF_PROPERTY_FONT_SIZE,
    BF_PROPERTY_LINE_HEIGHT,
    BF_PROPERTY_WHITE_SPACE,
    BF_PROPERTY_WORD_BREAK,
    BF_PROPERTY_TEXT,
    BF_PROPERTY_SOURCE,
    BF_PROPERTY_ANIMATE_WIDTH,
    BF_PROPERTY_ANIMATE_HEIGHT,
    BF_PROPERTY_ANIMATE_TRANSLATE,
    BF_PROPERTY_ANIMATE_OPACITY,
    BF_PROPERTY_ANIMATE_BACKGROUND_COLOR,
    BF_PROPERTY_ANIMATE_COLOR,
    BF_PROPERTY_COMPUTED_X,
    BF_PROPERTY_COMPUTED_Y,
    BF_PROPERTY_COMPUTED_WIDTH,
    BF_PROPERTY_COMPUTED_HEIGHT,
    BF_PROPERTY_SCROLL_OFFSET,
} BFPropertyId;

typedef enum {
    BF_UNIT_PX,
    BF_UNIT_PERCENT,
    BF_UNIT_AUTO,
    BF_UNIT_PT,
    BF_UNIT_FR,
    BF_UNIT_MIN_CONTENT,
    BF_UNIT_MAX_CONTENT,
    BF_UNIT_FIT_CONTENT,
} BFUnit;

typedef struct {
    float value;
    BFUnit unit;
} BFSize;

typedef enum {
    BF_POSITION_ABSOLUTE,
    BF_POSITION_FIXED,
    BF_POSITION_STATIC,
    BF_POSITION_RELATIVE,
    BF_POSITION_STICKY,
} BFPosition;

typedef enum {
    BF_DISPLAY_BLOCK,
    BF_DISPLAY_INLINE,
    BF_DISPLAY_FLEX,
    BF_DISPLAY_GRID,
    BF_DISPLAY_NONE,
} BFDisplay;

typedef enum {
    BF_FLEX_DIRECTION_ROW,
    BF_FLEX_DIRECTION_COL,
    BF_FLEX_DIRECTION_ROW_REVERSE,
    BF_FLEX_DIRECTION_COL_REVERSE,
} BFFlexDirection;

typedef enum {
    BF_JUSTIFY_CONTENT_FLEX_START,
    BF_JUSTIFY_CONTENT_FLEX_END,
    BF_JUSTIFY_CONTENT_CENTER,
    BF_JUSTIFY_CONTENT_SPACE_BETWEEN,
    BF_JUSTIFY_CONTENT_SPACE_AROUND,
    BF_JUSTIFY_CONTENT_SPACE_EVENLY,
    BF_JUSTIFY_CONTENT_NORMAL,
    BF_JUSTIFY_CONTENT_STRETCH,
    BF_JUSTIFY_CONTENT_START,
    BF_JUSTIFY_CONTENT_END,
} BFJustifyContent;

typedef enum {
    BF_ALIGN_ITEMS_STRETCH,
    BF_ALIGN_ITEMS_FLEX_START,
    BF_ALIGN_ITEMS_FLEX_END,
    BF_ALIGN_ITEMS_CENTER,
} BFAlignItems;

typedef enum {
    BF_FLEX_WRAP_NO_WRAP,
    BF_FLEX_WRAP_WRAP,
    BF_FLEX_WRAP_WRAP_REVERSE,
} BFFlexWrap;

typedef enum {
    BF_ALIGN_CONTENT_STRETCH,
    BF_ALIGN_CONTENT_FLEX_START,
    BF_ALIGN_CONTENT_FLEX_END,
    BF_ALIGN_CONTENT_CENTER,
    BF_ALIGN_CONTENT_SPACE_BETWEEN,
    BF_ALIGN_CONTENT_SPACE_AROUND,
    BF_ALIGN_CONTENT_SPACE_EVENLY,
    BF_ALIGN_CONTENT_NORMAL,
    BF_ALIGN_CONTENT_START,
    BF_ALIGN_CONTENT_END,
} BFAlignContent;

typedef enum {
    BF_ALIGN_SELF_AUTO,
    BF_ALIGN_SELF_STRETCH,
    BF_ALIGN_SELF_FLEX_START,
    BF_ALIGN_SELF_FLEX_END,
    BF_ALIGN_SELF_CENTER,
} BFAlignSelf;

typedef enum {
    BF_JUSTIFY_ITEMS_STRETCH,
    BF_JUSTIFY_ITEMS_START,
    BF_JUSTIFY_ITEMS_END,
    BF_JUSTIFY_ITEMS_CENTER,
} BFJustifyItems;

typedef enum {
    BF_JUSTIFY_SELF_AUTO,
    BF_JUSTIFY_SELF_STRETCH,
    BF_JUSTIFY_SELF_START,
    BF_JUSTIFY_SELF_END,
    BF_JUSTIFY_SELF_CENTER,
} BFJustifySelf;

typedef enum {
    BF_OVERFLOW_VISIBLE,
    BF_OVERFLOW_HIDDEN,
    BF_OVERFLOW_SCROLL,
} BFOverflow;

typedef enum {
    BF_POINTER_EVENTS_AUTO,
    BF_POINTER_EVENTS_NONE,
} BFPointerEvents;

typedef enum {
    BF_WHITE_SPACE_NORMAL,
    BF_WHITE_SPACE_NO_WRAP,
    BF_WHITE_SPACE_PRE,
    BF_WHITE_SPACE_PRE_WRAP,
} BFWhiteSpace;

typedef enum {
    BF_WORD_BREAK_NORMAL,
    BF_WORD_BREAK_BREAK_ALL,
} BFWordBreak;

typedef enum {
    BF_TEXT_ALIGN_START,
    BF_TEXT_ALIGN_LEFT,
    BF_TEXT_ALIGN_CENTER,
    BF_TEXT_ALIGN_RIGHT,
} BFTextAlign;

typedef enum {
    BF_TEXT_OVERFLOW_CLIP,
    BF_TEXT_OVERFLOW_ELLIPSIS,
    BF_TEXT_OVERFLOW_CUSTOM,
} BFTextOverflow;

typedef enum {
    BF_BORDER_STYLE_SOLID,
    BF_BORDER_STYLE_DASHED,
    BF_BORDER_STYLE_DOTTED,
    BF_BORDER_STYLE_DOUBLE,
} BFBorderStyle;

typedef enum {
    BF_EASING_LINEAR,
    BF_EASING_EASE_IN_QUAD,
    BF_EASING_EASE_OUT_QUAD,
    BF_EASING_EASE_IN_OUT_QUAD,
} BFEasing;

typedef enum {
    BF_OPERAND_INTEGER,
    BF_OPERAND_FLOAT,
    BF_OPERAND_SIZE,
    BF_OPERAND_STRING,
} BFOperandTag;

typedef struct {
    BFOperandTag tag;
    union {
        int64_t integer;
        double floating;
        BFSize size;
        const char* string;
    };
} BFOperand;

typedef struct {
    const uint64_t* ids;
    size_t count;
} BFCreatedIds;

typedef struct {
    const BFOperand* operands;
    size_t count;
} BFValue;

typedef enum {
    BF_EVENT_MOUSE_DOWN,
    BF_EVENT_MOUSE_UP,
    BF_EVENT_MOUSE_MOVE,
    BF_EVENT_MOUSE_DRAG,
    BF_EVENT_MOUSE_ENTER,
    BF_EVENT_MOUSE_LEAVE,
    BF_EVENT_CLICK,
    BF_EVENT_KEY_DOWN,
    BF_EVENT_KEY_UP,
    BF_EVENT_FOCUS,
    BF_EVENT_BLUR,
    BF_EVENT_SCROLL_WHEEL,
} BFEventType;

typedef enum {
    BF_MOUSE_BUTTON_NONE,
    BF_MOUSE_BUTTON_LEFT,
    BF_MOUSE_BUTTON_MIDDLE,
    BF_MOUSE_BUTTON_RIGHT,
} BFMouseButton;

typedef struct {
    bool shift;
    bool ctrl;
    bool alt;
    bool meta;
} BFModifiers;

typedef struct {
    float x;
    float y;
    BFMouseButton button;
    BFModifiers modifiers;
} BFMousePayload;

typedef struct {
    int keyCode;
    BFModifiers modifiers;
} BFKeyboardPayload;

typedef struct {
    float x;
    float y;
    float dx;
    float dy;
    BFModifiers modifiers;
} BFScrollPayload;

typedef struct {
    BFEventType type;
    const uint64_t* candidates;
    size_t candidateCount;
    union {
        BFMousePayload mouse;
        BFKeyboardPayload keyboard;
        BFScrollPayload scroll;
    };
} BFEvent;

typedef struct {
    const BFEvent* events;
    size_t count;
} BFEvents;

typedef struct BFRuntime BFRuntime;

#ifdef __cplusplus
extern "C" {
#endif

void bf_run_shared(void (*entry)(BFRuntime* runtime, void* args), void* args);
BFRuntime* bf_launch_gui(void);

BFNodeId bf_create(BFRuntime* runtime, BFElementKind kind);
void bf_set_property(BFRuntime* runtime, BFNodeId node, BFPropertyId property, const BFOperand* operands, size_t count);
void bf_unset(BFRuntime* runtime, BFNodeId node, BFPropertyId property);
void bf_append(BFRuntime* runtime, BFNodeId parent, BFNodeId child);
void bf_insert(BFRuntime* runtime, BFNodeId position, BFNodeId child);
void bf_remove(BFRuntime* runtime, BFNodeId node);
void bf_listen(BFRuntime* runtime, BFNodeId node, BFEventType type);
// return's ptrs are valid until next bf_publish_writes
BFCreatedIds bf_publish_writes(BFRuntime* runtime);
// return's ptrs are valid until next bf_read
BFValue bf_read(BFRuntime* runtime, uint64_t nodeId, BFPropertyId property);
BFEvents bf_wait_events(BFRuntime* runtime);

#ifdef __cplusplus
}
#endif
