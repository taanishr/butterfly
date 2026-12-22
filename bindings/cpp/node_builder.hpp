#pragma once

#include "runtime.hpp"
#include "types.hpp"
#include <cstdint>
#include <optional>
#include <simd/simd.h>
#include <string>
#include <type_traits>
#include <vector>

namespace gui {
    template <typename Derived>
    struct NodeBuilder {
        std::shared_ptr<Node> node;

        void remove() {
            bf_remove(currentRuntime->connection, node->id);
            if (node->id.tag == BF_NODE_KNOWN) {
                currentRuntime->nodes.erase(node->id.id);
            }
        }

        template <typename Handler>
        Derived& addEventListener(EventType type, Handler handler) {
            bf_listen(currentRuntime->connection, node->id, static_cast<BFEventType>(type));
            node->handlers[type].push_back([handler = std::move(handler)](const std::shared_ptr<Node>& target, Event& event) mutable {
                Derived builder{target};
                handler(builder, event);
            });
            return static_cast<Derived&>(*this);
        }

    protected:
        static BFOperand operand(int64_t value) {
            return {.tag = BF_OPERAND_INTEGER, .integer = value};
        }

        static BFOperand operand(double value) {
            return {.tag = BF_OPERAND_FLOAT, .floating = value};
        }

        static BFOperand operand(Size value) {
            return {.tag = BF_OPERAND_SIZE, .size = {value.value, static_cast<BFUnit>(value.unit)}};
        }

        static BFOperand operand(const std::string& value) {
            return {.tag = BF_OPERAND_STRING, .string = value.c_str()};
        }

        template <typename Enum>
            requires std::is_enum_v<Enum>
        static BFOperand operand(Enum value) {
            return operand(static_cast<int64_t>(value));
        }

        template <typename... Values>
        Derived& set(BFPropertyId property, const Values&... values) {
            const BFOperand operands[]{operand(values)...};
            bf_set_property(currentRuntime->connection, node->id, property, operands, sizeof...(values));
            return static_cast<Derived&>(*this);
        }

        Derived& unset(BFPropertyId property) {
            bf_unset(currentRuntime->connection, node->id, property);
            return static_cast<Derived&>(*this);
        }

        template <typename T>
        std::optional<T> get(BFPropertyId property) const {
            if (node->id.tag == BF_NODE_UNKNOWN) {
                return std::nullopt;
            }

            const auto [operands, count] = bf_read(currentRuntime->connection, node->id.id, property);
            if (count == 0) {
                return std::nullopt;
            }

            if constexpr (std::is_same_v<T, Size>) {
                return Size{operands[0].size.value, static_cast<Unit>(operands[0].size.unit)};
            } else if constexpr (std::is_same_v<T, std::string>) {
                return std::string{operands[0].string};
            } else if constexpr (std::is_same_v<T, float>) {
                return static_cast<float>(operands[0].floating);
            } else if constexpr (std::is_same_v<T, simd_float2>) {
                return simd_make_float2(operands[0].floating, operands[1].floating);
            } else if constexpr (std::is_same_v<T, simd_float4>) {
                return simd_make_float4(operands[0].floating, operands[1].floating, operands[2].floating, operands[3].floating);
            } else if constexpr (std::is_same_v<T, simd_float3x3>) {
                return simd_matrix(
                    simd_make_float3(operands[0].floating, operands[1].floating, operands[2].floating),
                    simd_make_float3(operands[3].floating, operands[4].floating, operands[5].floating),
                    simd_make_float3(operands[6].floating, operands[7].floating, operands[8].floating)
                );
            } else if constexpr (std::is_same_v<T, TextOverflow>) {
                return TextOverflow{static_cast<TextOverflow::Mode>(operands[0].integer), operands[1].string};
            } else if constexpr (std::is_same_v<T, std::vector<Size>>) {
                std::vector<Size> sizes;
                for (size_t i = 0; i < count; ++i) {
                    sizes.push_back({operands[i].size.value, static_cast<Unit>(operands[i].size.unit)});
                }
                return sizes;
            } else if constexpr (std::is_same_v<T, std::pair<int, int>>) {
                return std::pair{static_cast<int>(operands[0].integer), static_cast<int>(operands[1].integer)};
            } else {
                return static_cast<T>(operands[0].integer);
            }
        }
    };

    template <typename Derived>
    struct StyledNodeBuilder : NodeBuilder<Derived> {
        Derived& position(Position position) {
            return this->set(BF_PROPERTY_POSITION, position);
        }

        Derived& display(Display display) {
            return this->set(BF_PROPERTY_DISPLAY, display);
        }

        Derived& width(Size width) {
            return this->set(BF_PROPERTY_WIDTH, width);
        }

        Derived& animateWidth(Size target, double duration, Easing easing = Easing::Linear, std::optional<Size> from = std::nullopt) {
            if (from) {
                return this->set(BF_PROPERTY_ANIMATE_WIDTH, target, duration, easing, *from);
            }
            return this->set(BF_PROPERTY_ANIMATE_WIDTH, target, duration, easing);
        }

        Derived& minWidth(Size width) {
            return this->set(BF_PROPERTY_MIN_WIDTH, width);
        }

        Derived& maxWidth(Size width) {
            return this->set(BF_PROPERTY_MAX_WIDTH, width);
        }

        Derived& height(Size height) {
            return this->set(BF_PROPERTY_HEIGHT, height);
        }

        Derived& animateHeight(Size target, double duration, Easing easing = Easing::Linear, std::optional<Size> from = std::nullopt) {
            if (from) {
                return this->set(BF_PROPERTY_ANIMATE_HEIGHT, target, duration, easing, *from);
            }
            return this->set(BF_PROPERTY_ANIMATE_HEIGHT, target, duration, easing);
        }

        Derived& minHeight(Size height) {
            return this->set(BF_PROPERTY_MIN_HEIGHT, height);
        }

        Derived& maxHeight(Size height) {
            return this->set(BF_PROPERTY_MAX_HEIGHT, height);
        }

        Derived& aspectRatio(float width, float height = 1.0f) {
            return this->set(BF_PROPERTY_ASPECT_RATIO, width, height);
        }

        Derived& top(Size top) {
            return this->set(BF_PROPERTY_TOP, top);
        }

        Derived& right(Size right) {
            return this->set(BF_PROPERTY_RIGHT, right);
        }

        Derived& bottom(Size bottom) {
            return this->set(BF_PROPERTY_BOTTOM, bottom);
        }

        Derived& left(Size left) {
            return this->set(BF_PROPERTY_LEFT, left);
        }

        Derived& flexDirection(FlexDirection direction) {
            return this->set(BF_PROPERTY_FLEX_DIRECTION, direction);
        }

        Derived& justifyContent(JustifyContent justifyContent) {
            return this->set(BF_PROPERTY_JUSTIFY_CONTENT, justifyContent);
        }

        Derived& alignItems(AlignItems alignItems) {
            return this->set(BF_PROPERTY_ALIGN_ITEMS, alignItems);
        }

        Derived& flexWrap(FlexWrap wrap) {
            return this->set(BF_PROPERTY_FLEX_WRAP, wrap);
        }

        Derived& alignContent(AlignContent alignContent) {
            return this->set(BF_PROPERTY_ALIGN_CONTENT, alignContent);
        }

        Derived& alignSelf(AlignSelf alignSelf) {
            return this->set(BF_PROPERTY_ALIGN_SELF, alignSelf);
        }

        Derived& justifyItems(JustifyItems justifyItems) {
            return this->set(BF_PROPERTY_JUSTIFY_ITEMS, justifyItems);
        }

        Derived& justifySelf(JustifySelf justifySelf) {
            return this->set(BF_PROPERTY_JUSTIFY_SELF, justifySelf);
        }

        Derived& overflow(Overflow overflow) {
            return this->set(BF_PROPERTY_OVERFLOW, overflow);
        }

        Derived& translate(simd_float2 translate) {
            return this->set(BF_PROPERTY_TRANSLATE, translate.x, translate.y);
        }

        Derived& animateTranslate(simd_float2 target, double duration, Easing easing = Easing::Linear, std::optional<simd_float2> from = std::nullopt) {
            if (from) {
                const simd_float2 initial = *from;
                return this->set(BF_PROPERTY_ANIMATE_TRANSLATE, target.x, target.y, duration, easing, initial.x, initial.y);
            }
            return this->set(BF_PROPERTY_ANIMATE_TRANSLATE, target.x, target.y, duration, easing);
        }

        Derived& rotate(float rotate) {
            return this->set(BF_PROPERTY_ROTATE, rotate);
        }

        Derived& scale(simd_float2 scale) {
            return this->set(BF_PROPERTY_SCALE, scale.x, scale.y);
        }

        Derived& transformOrigin(Size x, Size y) {
            return this->set(BF_PROPERTY_TRANSFORM_ORIGIN, x, y);
        }

        Derived& opacity(float opacity) {
            return this->set(BF_PROPERTY_OPACITY, opacity);
        }

        Derived& animateOpacity(float target, double duration, Easing easing = Easing::Linear, std::optional<float> from = std::nullopt) {
            if (from) {
                return this->set(BF_PROPERTY_ANIMATE_OPACITY, target, duration, easing, *from);
            }
            return this->set(BF_PROPERTY_ANIMATE_OPACITY, target, duration, easing);
        }

        Derived& transform(std::optional<simd_float3x3> transform) {
            if (!transform) {
                return this->unset(BF_PROPERTY_TRANSFORM);
            }
            const auto& columns = transform->columns;
            return this->set(
                BF_PROPERTY_TRANSFORM,
                columns[0].x, columns[0].y, columns[0].z,
                columns[1].x, columns[1].y, columns[1].z,
                columns[2].x, columns[2].y, columns[2].z
            );
        }

        Derived& pointerEvents(PointerEvents pointerEvents) {
            return this->set(BF_PROPERTY_POINTER_EVENTS, pointerEvents);
        }

        Derived& textOverflow(const TextOverflow& textOverflow) {
            return this->set(BF_PROPERTY_TEXT_OVERFLOW, textOverflow.mode, textOverflow.ending);
        }

        Derived& textAlign(TextAlign textAlign) {
            return this->set(BF_PROPERTY_TEXT_ALIGN, textAlign);
        }

        Derived& flexGrow(Size grow) {
            return this->set(BF_PROPERTY_FLEX_GROW, grow);
        }

        Derived& flexGap(Size gap) {
            return this->set(BF_PROPERTY_FLEX_GAP, gap);
        }

        Derived& flexShrink(Size shrink) {
            return this->set(BF_PROPERTY_FLEX_SHRINK, shrink);
        }

        Derived& gridTemplateColumns(const std::vector<Size>& tracks) {
            std::vector<BFOperand> operands;
            for (const auto& track : tracks) {
                operands.push_back(this->operand(track));
            }
            bf_set_property(currentRuntime->connection, this->node->id, BF_PROPERTY_GRID_TEMPLATE_COLUMNS, operands.data(), operands.size());
            return static_cast<Derived&>(*this);
        }

        Derived& gridTemplateRows(const std::vector<Size>& tracks) {
            std::vector<BFOperand> operands;
            for (const auto& track : tracks) {
                operands.push_back(this->operand(track));
            }
            bf_set_property(currentRuntime->connection, this->node->id, BF_PROPERTY_GRID_TEMPLATE_ROWS, operands.data(), operands.size());
            return static_cast<Derived&>(*this);
        }

        Derived& gridColumnGap(Size gap) {
            return this->set(BF_PROPERTY_GRID_COLUMN_GAP, gap);
        }

        Derived& gridRowGap(Size gap) {
            return this->set(BF_PROPERTY_GRID_ROW_GAP, gap);
        }

        Derived& gridColumn(int64_t start, int64_t end = 0) {
            return this->set(BF_PROPERTY_GRID_COLUMN, start, end);
        }

        Derived& gridRow(int64_t start, int64_t end = 0) {
            return this->set(BF_PROPERTY_GRID_ROW, start, end);
        }

        Derived& cornerRadius(Size radius) {
            return this->set(BF_PROPERTY_CORNER_RADIUS, radius);
        }

        Derived& cornerRadiusTopLeft(Size radius) {
            return this->set(BF_PROPERTY_CORNER_RADIUS_TOP_LEFT, radius);
        }

        Derived& cornerRadiusTopRight(Size radius) {
            return this->set(BF_PROPERTY_CORNER_RADIUS_TOP_RIGHT, radius);
        }

        Derived& cornerRadiusBottomRight(Size radius) {
            return this->set(BF_PROPERTY_CORNER_RADIUS_BOTTOM_RIGHT, radius);
        }

        Derived& cornerRadiusBottomLeft(Size radius) {
            return this->set(BF_PROPERTY_CORNER_RADIUS_BOTTOM_LEFT, radius);
        }

        Derived& borderWidth(Size width) {
            return this->set(BF_PROPERTY_BORDER_WIDTH, width);
        }

        Derived& borderTopWidth(Size width) {
            return this->set(BF_PROPERTY_BORDER_TOP_WIDTH, width);
        }

        Derived& borderRightWidth(Size width) {
            return this->set(BF_PROPERTY_BORDER_RIGHT_WIDTH, width);
        }

        Derived& borderBottomWidth(Size width) {
            return this->set(BF_PROPERTY_BORDER_BOTTOM_WIDTH, width);
        }

        Derived& borderLeftWidth(Size width) {
            return this->set(BF_PROPERTY_BORDER_LEFT_WIDTH, width);
        }

        Derived& borderColor(simd_float4 color) {
            return this->set(BF_PROPERTY_BORDER_COLOR, color.x, color.y, color.z, color.w);
        }

        Derived& borderStyle(BorderStyle borderStyle) {
            return this->set(BF_PROPERTY_BORDER_STYLE, borderStyle);
        }

        Derived& shadowOffsetX(Size offset) {
            return this->set(BF_PROPERTY_SHADOW_OFFSET_X, offset);
        }

        Derived& shadowOffsetY(Size offset) {
            return this->set(BF_PROPERTY_SHADOW_OFFSET_Y, offset);
        }

        Derived& shadowBlur(Size blur) {
            return this->set(BF_PROPERTY_SHADOW_BLUR, blur);
        }

        Derived& shadowSpread(Size spread) {
            return this->set(BF_PROPERTY_SHADOW_SPREAD, spread);
        }

        Derived& shadowColor(simd_float4 color) {
            return this->set(BF_PROPERTY_SHADOW_COLOR, color.x, color.y, color.z, color.w);
        }

        Derived& shadowInset(bool inset) {
            return this->set(BF_PROPERTY_SHADOW_INSET, static_cast<int64_t>(inset));
        }

        Derived& padding(Size padding) {
            return this->set(BF_PROPERTY_PADDING, padding);
        }

        Derived& paddingTop(Size padding) {
            return this->set(BF_PROPERTY_PADDING_TOP, padding);
        }

        Derived& paddingRight(Size padding) {
            return this->set(BF_PROPERTY_PADDING_RIGHT, padding);
        }

        Derived& paddingBottom(Size padding) {
            return this->set(BF_PROPERTY_PADDING_BOTTOM, padding);
        }

        Derived& paddingLeft(Size padding) {
            return this->set(BF_PROPERTY_PADDING_LEFT, padding);
        }

        Derived& margin(float margin) {
            return this->margin(Size::px(margin));
        }

        Derived& margin(Size margin) {
            return this->set(BF_PROPERTY_MARGIN, margin);
        }

        Derived& marginTop(float margin) {
            return this->marginTop(Size::px(margin));
        }

        Derived& marginTop(Size margin) {
            return this->set(BF_PROPERTY_MARGIN_TOP, margin);
        }

        Derived& marginRight(float margin) {
            return this->marginRight(Size::px(margin));
        }

        Derived& marginRight(Size margin) {
            return this->set(BF_PROPERTY_MARGIN_RIGHT, margin);
        }

        Derived& marginBottom(float margin) {
            return this->marginBottom(Size::px(margin));
        }

        Derived& marginBottom(Size margin) {
            return this->set(BF_PROPERTY_MARGIN_BOTTOM, margin);
        }

        Derived& marginLeft(float margin) {
            return this->marginLeft(Size::px(margin));
        }

        Derived& marginLeft(Size margin) {
            return this->set(BF_PROPERTY_MARGIN_LEFT, margin);
        }

        Derived& zIndex(std::optional<int64_t> zIndex) {
            if (!zIndex) {
                return this->unset(BF_PROPERTY_Z_INDEX);
            }
            return this->set(BF_PROPERTY_Z_INDEX, *zIndex);
        }

        Derived& backgroundColor(simd_float4 color) {
            return this->set(BF_PROPERTY_BACKGROUND_COLOR, color.x, color.y, color.z, color.w);
        }

        Derived& animateBackgroundColor(simd_float4 target, double duration, Easing easing = Easing::Linear, std::optional<simd_float4> from = std::nullopt) {
            if (from) {
                const simd_float4 initial = *from;
                return this->set(
                    BF_PROPERTY_ANIMATE_BACKGROUND_COLOR,
                    target.x, target.y, target.z, target.w,
                    duration, easing,
                    initial.x, initial.y, initial.z, initial.w
                );
            }
            return this->set(BF_PROPERTY_ANIMATE_BACKGROUND_COLOR, target.x, target.y, target.z, target.w, duration, easing);
        }

        Derived& color(simd_float4 color) {
            return this->set(BF_PROPERTY_COLOR, color.x, color.y, color.z, color.w);
        }

        Derived& animateColor(simd_float4 target, double duration, Easing easing = Easing::Linear, std::optional<simd_float4> from = std::nullopt) {
            if (from) {
                const simd_float4 initial = *from;
                return this->set(
                    BF_PROPERTY_ANIMATE_COLOR,
                    target.x, target.y, target.z, target.w,
                    duration, easing,
                    initial.x, initial.y, initial.z, initial.w
                );
            }
            return this->set(BF_PROPERTY_ANIMATE_COLOR, target.x, target.y, target.z, target.w, duration, easing);
        }

        Derived& font(const std::string& fontPath) {
            return this->set(BF_PROPERTY_FONT, fontPath);
        }

        Derived& fontSize(Size size) {
            return this->set(BF_PROPERTY_FONT_SIZE, size);
        }

        Derived& lineHeight(float multiplier) {
            return this->set(BF_PROPERTY_LINE_HEIGHT, multiplier);
        }

        Derived& whiteSpace(WhiteSpace value) {
            return this->set(BF_PROPERTY_WHITE_SPACE, value);
        }

        Derived& wordBreak(WordBreak value) {
            return this->set(BF_PROPERTY_WORD_BREAK, value);
        }

        std::optional<Position> position() const {
            return this->template get<Position>(BF_PROPERTY_POSITION);
        }

        std::optional<Display> display() const {
            return this->template get<Display>(BF_PROPERTY_DISPLAY);
        }

        std::optional<Size>width() const {
            return this->template get<Size>(BF_PROPERTY_WIDTH);
        }

        std::optional<Size>minWidth() const {
            return this->template get<Size>(BF_PROPERTY_MIN_WIDTH);
        }

        std::optional<Size> maxWidth() const {
            return this->template get<Size>(BF_PROPERTY_MAX_WIDTH);
        }

        std::optional<Size>height() const {
            return this->template get<Size>(BF_PROPERTY_HEIGHT);
        }

        std::optional<Size>minHeight() const {
            return this->template get<Size>(BF_PROPERTY_MIN_HEIGHT);
        }

        std::optional<Size> maxHeight() const {
            return this->template get<Size>(BF_PROPERTY_MAX_HEIGHT);
        }

        std::optional<Size> top() const {
            return this->template get<Size>(BF_PROPERTY_TOP);
        }

        std::optional<Size> right() const {
            return this->template get<Size>(BF_PROPERTY_RIGHT);
        }

        std::optional<Size> bottom() const {
            return this->template get<Size>(BF_PROPERTY_BOTTOM);
        }

        std::optional<Size> left() const {
            return this->template get<Size>(BF_PROPERTY_LEFT);
        }

        std::optional<FlexDirection> flexDirection() const {
            return this->template get<FlexDirection>(BF_PROPERTY_FLEX_DIRECTION);
        }

        std::optional<JustifyContent> justifyContent() const {
            return this->template get<JustifyContent>(BF_PROPERTY_JUSTIFY_CONTENT);
        }

        std::optional<AlignItems> alignItems() const {
            return this->template get<AlignItems>(BF_PROPERTY_ALIGN_ITEMS);
        }

        std::optional<FlexWrap> flexWrap() const {
            return this->template get<FlexWrap>(BF_PROPERTY_FLEX_WRAP);
        }

        std::optional<AlignContent> alignContent() const {
            return this->template get<AlignContent>(BF_PROPERTY_ALIGN_CONTENT);
        }

        std::optional<AlignSelf> alignSelf() const {
            return this->template get<AlignSelf>(BF_PROPERTY_ALIGN_SELF);
        }

        std::optional<JustifyItems> justifyItems() const {
            return this->template get<JustifyItems>(BF_PROPERTY_JUSTIFY_ITEMS);
        }

        std::optional<JustifySelf> justifySelf() const {
            return this->template get<JustifySelf>(BF_PROPERTY_JUSTIFY_SELF);
        }

        std::optional<Overflow> overflow() const {
            return this->template get<Overflow>(BF_PROPERTY_OVERFLOW);
        }

        std::optional<simd_float2> translate() const {
            return this->template get<simd_float2>(BF_PROPERTY_TRANSLATE);
        }

        std::optional<float> rotate() const {
            return this->template get<float>(BF_PROPERTY_ROTATE);
        }

        std::optional<simd_float2> scale() const {
            return this->template get<simd_float2>(BF_PROPERTY_SCALE);
        }

        std::optional<float> opacity() const {
            return this->template get<float>(BF_PROPERTY_OPACITY);
        }

        std::optional<simd_float3x3> transform() const {
            return this->template get<simd_float3x3>(BF_PROPERTY_TRANSFORM);
        }

        std::optional<PointerEvents> pointerEvents() const {
            return this->template get<PointerEvents>(BF_PROPERTY_POINTER_EVENTS);
        }

        std::optional<TextAlign> textAlign() const {
            return this->template get<TextAlign>(BF_PROPERTY_TEXT_ALIGN);
        }

        std::optional<Size>flexGrow() const {
            return this->template get<Size>(BF_PROPERTY_FLEX_GROW);
        }

        std::optional<Size>flexGap() const {
            return this->template get<Size>(BF_PROPERTY_FLEX_GAP);
        }

        std::optional<Size>flexShrink() const {
            return this->template get<Size>(BF_PROPERTY_FLEX_SHRINK);
        }

        std::optional<Size>gridColumnGap() const {
            return this->template get<Size>(BF_PROPERTY_GRID_COLUMN_GAP);
        }

        std::optional<Size>gridRowGap() const {
            return this->template get<Size>(BF_PROPERTY_GRID_ROW_GAP);
        }

        std::optional<Size>cornerRadius() const {
            return this->template get<Size>(BF_PROPERTY_CORNER_RADIUS);
        }

        std::optional<Size> cornerRadiusTopLeft() const {
            return this->template get<Size>(BF_PROPERTY_CORNER_RADIUS_TOP_LEFT);
        }

        std::optional<Size> cornerRadiusTopRight() const {
            return this->template get<Size>(BF_PROPERTY_CORNER_RADIUS_TOP_RIGHT);
        }

        std::optional<Size> cornerRadiusBottomRight() const {
            return this->template get<Size>(BF_PROPERTY_CORNER_RADIUS_BOTTOM_RIGHT);
        }

        std::optional<Size> cornerRadiusBottomLeft() const {
            return this->template get<Size>(BF_PROPERTY_CORNER_RADIUS_BOTTOM_LEFT);
        }

        std::optional<Size>borderWidth() const {
            return this->template get<Size>(BF_PROPERTY_BORDER_WIDTH);
        }

        std::optional<Size> borderTopWidth() const {
            return this->template get<Size>(BF_PROPERTY_BORDER_TOP_WIDTH);
        }

        std::optional<Size> borderRightWidth() const {
            return this->template get<Size>(BF_PROPERTY_BORDER_RIGHT_WIDTH);
        }

        std::optional<Size> borderBottomWidth() const {
            return this->template get<Size>(BF_PROPERTY_BORDER_BOTTOM_WIDTH);
        }

        std::optional<Size> borderLeftWidth() const {
            return this->template get<Size>(BF_PROPERTY_BORDER_LEFT_WIDTH);
        }

        std::optional<simd_float4> borderColor() const {
            return this->template get<simd_float4>(BF_PROPERTY_BORDER_COLOR);
        }

        std::optional<BorderStyle> borderStyle() const {
            return this->template get<BorderStyle>(BF_PROPERTY_BORDER_STYLE);
        }

        std::optional<Size>shadowOffsetX() const {
            return this->template get<Size>(BF_PROPERTY_SHADOW_OFFSET_X);
        }

        std::optional<Size>shadowOffsetY() const {
            return this->template get<Size>(BF_PROPERTY_SHADOW_OFFSET_Y);
        }

        std::optional<Size>shadowBlur() const {
            return this->template get<Size>(BF_PROPERTY_SHADOW_BLUR);
        }

        std::optional<Size>shadowSpread() const {
            return this->template get<Size>(BF_PROPERTY_SHADOW_SPREAD);
        }

        std::optional<simd_float4> shadowColor() const {
            return this->template get<simd_float4>(BF_PROPERTY_SHADOW_COLOR);
        }

        std::optional<bool> shadowInset() const {
            return this->template get<bool>(BF_PROPERTY_SHADOW_INSET);
        }

        std::optional<Size>padding() const {
            return this->template get<Size>(BF_PROPERTY_PADDING);
        }

        std::optional<Size> paddingTop() const {
            return this->template get<Size>(BF_PROPERTY_PADDING_TOP);
        }

        std::optional<Size> paddingRight() const {
            return this->template get<Size>(BF_PROPERTY_PADDING_RIGHT);
        }

        std::optional<Size> paddingBottom() const {
            return this->template get<Size>(BF_PROPERTY_PADDING_BOTTOM);
        }

        std::optional<Size> paddingLeft() const {
            return this->template get<Size>(BF_PROPERTY_PADDING_LEFT);
        }

        std::optional<Size>margin() const {
            return this->template get<Size>(BF_PROPERTY_MARGIN);
        }

        std::optional<Size> marginTop() const {
            return this->template get<Size>(BF_PROPERTY_MARGIN_TOP);
        }

        std::optional<Size> marginRight() const {
            return this->template get<Size>(BF_PROPERTY_MARGIN_RIGHT);
        }

        std::optional<Size> marginBottom() const {
            return this->template get<Size>(BF_PROPERTY_MARGIN_BOTTOM);
        }

        std::optional<Size> marginLeft() const {
            return this->template get<Size>(BF_PROPERTY_MARGIN_LEFT);
        }

        std::optional<int64_t> zIndex() const {
            return this->template get<int64_t>(BF_PROPERTY_Z_INDEX);
        }

        std::optional<simd_float4> backgroundColor() const {
            return this->template get<simd_float4>(BF_PROPERTY_BACKGROUND_COLOR);
        }

        std::optional<simd_float4> color() const {
            return this->template get<simd_float4>(BF_PROPERTY_COLOR);
        }

        std::optional<std::string> font() const {
            return this->template get<std::string>(BF_PROPERTY_FONT);
        }

        std::optional<Size> fontSize() const {
            return this->template get<Size>(BF_PROPERTY_FONT_SIZE);
        }

        std::optional<std::pair<Size, Size>> transformOrigin() const {
            const auto origin = this->template get<std::vector<Size>>(BF_PROPERTY_TRANSFORM_ORIGIN);
            if (!origin) {
                return std::nullopt;
            }
            return std::pair{(*origin)[0], (*origin)[1]};
        }

        std::optional<TextOverflow> textOverflow() const {
            return this->template get<TextOverflow>(BF_PROPERTY_TEXT_OVERFLOW);
        }

        std::optional<std::vector<Size>> gridTemplateColumns() const {
            return this->template get<std::vector<Size>>(BF_PROPERTY_GRID_TEMPLATE_COLUMNS);
        }

        std::optional<std::vector<Size>> gridTemplateRows() const {
            return this->template get<std::vector<Size>>(BF_PROPERTY_GRID_TEMPLATE_ROWS);
        }

        std::optional<GridPlacement> gridPlacement() const {
            const auto column = this->template get<std::pair<int, int>>(BF_PROPERTY_GRID_COLUMN);
            const auto row = this->template get<std::pair<int, int>>(BF_PROPERTY_GRID_ROW);
            if (!column || !row) {
                return std::nullopt;
            }
            return GridPlacement{column->first, column->second, row->first, row->second};
        }
    };

    struct Div : StyledNodeBuilder<Div> {
        template <typename... Children>
        Div& operator()(const Children&... children) {
            (bf_append(currentRuntime->connection, node->id, children.node->id), ...);
            return *this;
        }
    };

    struct Image : StyledNodeBuilder<Image> {
        Image& source(const std::string& path) {
            return set(BF_PROPERTY_SOURCE, path);
        }
    };

    struct Svg : StyledNodeBuilder<Svg> {
        Svg& source(const std::string& path) {
            return set(BF_PROPERTY_SOURCE, path);
        }
    };

    struct Text : NodeBuilder<Text> {
        Text& text(const std::string& text) {
            return set(BF_PROPERTY_TEXT, text);
        }

        std::optional<std::string> text() const {
            return get<std::string>(BF_PROPERTY_TEXT);
        }
    };

    Div div();
    Div div(Size width, Size height, simd_float4 color);
    Div span();
    Text text(const std::string& text);
    Image image(const std::string& path, Size width = Size::px(0), Size height = Size::px(0));
    Svg svg(const std::string& path, Size width = Size::px(0), Size height = Size::px(0));
}
