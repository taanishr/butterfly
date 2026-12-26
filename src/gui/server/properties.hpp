#pragma once

#include "gui/primitives/text.hpp"
#include "protocol/messages.hpp"
#include "protocol/protocol.hpp"
#include "gui/tree/render_tree.hpp"
#include "gui/rendering/simd_helpers.hpp"
#include <algorithm>

namespace tree {
    template <Property P, typename... Args>
    void apply(RenderTree& tree, TreeNode& node, Args... args) = delete;

    template <>
    inline void apply<Property::Width>(RenderTree& tree, TreeNode& node, Size width) {
        node.shared.width = width;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MinWidth>(RenderTree& tree, TreeNode& node, Size minWidth) {
        node.shared.minWidth = minWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MaxWidth>(RenderTree& tree, TreeNode& node, std::optional<Size> maxWidth) {
        node.shared.maxWidth = maxWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Height>(RenderTree& tree, TreeNode& node, Size height) {
        node.shared.height = height;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MinHeight>(RenderTree& tree, TreeNode& node, Size minHeight) {
        node.shared.minHeight = minHeight;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MaxHeight>(RenderTree& tree, TreeNode& node, std::optional<Size> maxHeight) {
        node.shared.maxHeight = maxHeight;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Top>(RenderTree& tree, TreeNode& node, std::optional<Size> top) {
        node.shared.top = top;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Right>(RenderTree& tree, TreeNode& node, std::optional<Size> right) {
        node.shared.right = right;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Bottom>(RenderTree& tree, TreeNode& node, std::optional<Size> bottom) {
        node.shared.bottom = bottom;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Left>(RenderTree& tree, TreeNode& node, std::optional<Size> left) {
        node.shared.left = left;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Position>(RenderTree& tree, TreeNode& node, Position position) {
        node.shared.position = position;

        auto* immediateParent = node.parent;
        auto* logicalParent = immediateParent && immediateParent->metadata.anonymous ? immediateParent->parent : immediateParent;
        tree.markDirty(&node, layoutDirtyBits() | DirtyBits::PaintOrder);
        tree.markDirty(logicalParent, layoutDirtyBits() | DirtyBits::Fixup);
    }

    template <>
    inline void apply<Property::Display>(RenderTree& tree, TreeNode& node, Display display) {
        node.shared.display = display;

        auto* immediateParent = node.parent;
        auto* logicalParent = immediateParent && immediateParent->metadata.anonymous ? immediateParent->parent : immediateParent;
        tree.markDirty(&node, layoutDirtyBits() | DirtyBits::PaintOrder | DirtyBits::Fixup);
        tree.markSubtreeDirty(&node, DirtyBits::Atomize);
        tree.markDirty(logicalParent, layoutDirtyBits() | DirtyBits::Fixup);
    }

    template <>
    inline void apply<Property::FlexDirection>(RenderTree& tree, TreeNode& node, FlexDirection flexDirection) {
        node.shared.flexDirection = flexDirection;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::JustifyContent>(RenderTree& tree, TreeNode& node, JustifyContent justifyContent) {
        node.shared.justifyContent = justifyContent;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::AlignItems>(RenderTree& tree, TreeNode& node, AlignItems alignItems) {
        node.shared.alignItems = alignItems;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::FlexWrap>(RenderTree& tree, TreeNode& node, FlexWrap flexWrap) {
        node.shared.flexWrap = flexWrap;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::AlignContent>(RenderTree& tree, TreeNode& node, AlignContent alignContent) {
        node.shared.alignContent = alignContent;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::AlignSelf>(RenderTree& tree, TreeNode& node, AlignSelf alignSelf) {
        node.shared.alignSelf = alignSelf;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::JustifyItems>(RenderTree& tree, TreeNode& node, JustifyItems justifyItems) {
        node.shared.justifyItems = justifyItems;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::JustifySelf>(RenderTree& tree, TreeNode& node, JustifySelf justifySelf) {
        node.shared.justifySelf = justifySelf;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::FlexGrow>(RenderTree& tree, TreeNode& node, Size flexGrow) {
        node.shared.flexGrow = flexGrow;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::FlexGap>(RenderTree& tree, TreeNode& node, Size flexGap) {
        node.shared.flexGap = flexGap;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::FlexShrink>(RenderTree& tree, TreeNode& node, Size flexShrink) {
        node.shared.flexShrink = flexShrink;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridTemplateColumns>(RenderTree& tree, TreeNode& node, std::vector<Size> tracks) {
        node.shared.gridTemplateColumns = std::move(tracks);
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridTemplateRows>(RenderTree& tree, TreeNode& node, std::vector<Size> tracks) {
        node.shared.gridTemplateRows = std::move(tracks);
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridColumnGap>(RenderTree& tree, TreeNode& node, Size gridColumnGap) {
        node.shared.gridColumnGap = gridColumnGap;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridRowGap>(RenderTree& tree, TreeNode& node, Size gridRowGap) {
        node.shared.gridRowGap = gridRowGap;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridColumn>(RenderTree& tree, TreeNode& node, int start, int end) {
        node.shared.gridPlacement.colStart = start;
        node.shared.gridPlacement.colEnd = end;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::GridRow>(RenderTree& tree, TreeNode& node, int start, int end) {
        node.shared.gridPlacement.rowStart = start;
        node.shared.gridPlacement.rowEnd = end;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Padding>(RenderTree& tree, TreeNode& node, Size padding) {
        node.shared.padding = padding;
        node.shared.paddingTop = padding;
        node.shared.paddingRight = padding;
        node.shared.paddingBottom = padding;
        node.shared.paddingLeft = padding;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::PaddingTop>(RenderTree& tree, TreeNode& node, std::optional<Size> paddingTop) {
        node.shared.paddingTop = paddingTop;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::PaddingRight>(RenderTree& tree, TreeNode& node, std::optional<Size> paddingRight) {
        node.shared.paddingRight = paddingRight;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::PaddingBottom>(RenderTree& tree, TreeNode& node, std::optional<Size> paddingBottom) {
        node.shared.paddingBottom = paddingBottom;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::PaddingLeft>(RenderTree& tree, TreeNode& node, std::optional<Size> paddingLeft) {
        node.shared.paddingLeft = paddingLeft;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::Margin>(RenderTree& tree, TreeNode& node, Size margin) {
        node.shared.margin = margin;
        node.shared.marginTop = margin;
        node.shared.marginRight = margin;
        node.shared.marginBottom = margin;
        node.shared.marginLeft = margin;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MarginTop>(RenderTree& tree, TreeNode& node, std::optional<Size> marginTop) {
        node.shared.marginTop = marginTop;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MarginRight>(RenderTree& tree, TreeNode& node, std::optional<Size> marginRight) {
        node.shared.marginRight = marginRight;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MarginBottom>(RenderTree& tree, TreeNode& node, std::optional<Size> marginBottom) {
        node.shared.marginBottom = marginBottom;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::MarginLeft>(RenderTree& tree, TreeNode& node, std::optional<Size> marginLeft) {
        node.shared.marginLeft = marginLeft;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::CornerRadius>(RenderTree& tree, TreeNode& node, Size cornerRadius) {
        node.shared.cornerRadius = cornerRadius;
        node.shared.cornerRadiusTopLeft = cornerRadius;
        node.shared.cornerRadiusTopRight = cornerRadius;
        node.shared.cornerRadiusBottomRight = cornerRadius;
        node.shared.cornerRadiusBottomLeft = cornerRadius;
        tree.markDirty(&node, DirtyBits::PostLayout);
    }

    template <>
    inline void apply<Property::CornerRadiusTopLeft>(RenderTree& tree, TreeNode& node, std::optional<Size> cornerRadiusTopLeft) {
        node.shared.cornerRadiusTopLeft = cornerRadiusTopLeft;
        tree.markDirty(&node, DirtyBits::PostLayout);
    }

    template <>
    inline void apply<Property::CornerRadiusTopRight>(RenderTree& tree, TreeNode& node, std::optional<Size> cornerRadiusTopRight) {
        node.shared.cornerRadiusTopRight = cornerRadiusTopRight;
        tree.markDirty(&node, DirtyBits::PostLayout);
    }

    template <>
    inline void apply<Property::CornerRadiusBottomRight>(RenderTree& tree, TreeNode& node, std::optional<Size> cornerRadiusBottomRight) {
        node.shared.cornerRadiusBottomRight = cornerRadiusBottomRight;
        tree.markDirty(&node, DirtyBits::PostLayout);
    }

    template <>
    inline void apply<Property::CornerRadiusBottomLeft>(RenderTree& tree, TreeNode& node, std::optional<Size> cornerRadiusBottomLeft) {
        node.shared.cornerRadiusBottomLeft = cornerRadiusBottomLeft;
        tree.markDirty(&node, DirtyBits::PostLayout);
    }

    template <>
    inline void apply<Property::BorderWidth>(RenderTree& tree, TreeNode& node, Size width) {
        node.shared.border.width = width;
        node.shared.border.topWidth = width;
        node.shared.border.rightWidth = width;
        node.shared.border.bottomWidth = width;
        node.shared.border.leftWidth = width;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::BorderTopWidth>(RenderTree& tree, TreeNode& node, std::optional<Size> topWidth) {
        node.shared.border.topWidth = topWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::BorderRightWidth>(RenderTree& tree, TreeNode& node, std::optional<Size> rightWidth) {
        node.shared.border.rightWidth = rightWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::BorderBottomWidth>(RenderTree& tree, TreeNode& node, std::optional<Size> bottomWidth) {
        node.shared.border.bottomWidth = bottomWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::BorderLeftWidth>(RenderTree& tree, TreeNode& node, std::optional<Size> leftWidth) {
        node.shared.border.leftWidth = leftWidth;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::BorderColor>(RenderTree& tree, TreeNode& node, simd_float4 color) {
        node.shared.border.color = color;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::BorderStyle>(RenderTree& tree, TreeNode& node, style::BorderStyle borderStyle) {
        node.shared.border.style = borderStyle;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowOffsetX>(RenderTree& tree, TreeNode& node, Size offsetX) {
        node.shared.boxShadow.offsetX = offsetX;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowOffsetY>(RenderTree& tree, TreeNode& node, Size offsetY) {
        node.shared.boxShadow.offsetY = offsetY;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowBlur>(RenderTree& tree, TreeNode& node, Size blur) {
        node.shared.boxShadow.blur = blur;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowSpread>(RenderTree& tree, TreeNode& node, Size spread) {
        node.shared.boxShadow.spread = spread;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowColor>(RenderTree& tree, TreeNode& node, simd_float4 color) {
        node.shared.boxShadow.color = color;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ShadowInset>(RenderTree& tree, TreeNode& node, bool inset) {
        node.shared.boxShadow.inset = inset;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::Overflow>(RenderTree& tree, TreeNode& node, Overflow overflow) {
        node.shared.overflow = overflow;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::PointerEvents>(RenderTree& tree, TreeNode& node, PointerEvents pointerEvents) {
        node.shared.pointerEvents = pointerEvents;
    }

    template <>
    inline void apply<Property::Opacity>(RenderTree& tree, TreeNode& node, float opacity) {
        node.shared.opacity = std::clamp(opacity, 0.0f, 1.0f);
        tree.markDirty(&node, DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::BackgroundColor>(RenderTree& tree, TreeNode& node, simd_float4 backgroundColor) {
        node.shared.backgroundColor = backgroundColor;
        tree.markDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::ZIndex>(RenderTree& tree, TreeNode& node, std::optional<int64_t> zIndex) {
        node.zIndex = zIndex;
        tree.markDirty(&node, DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::Translate>(RenderTree& tree, TreeNode& node, simd_float2 translate) {
        auto& shared = node.shared;
        shared.translate = translate;
        shared.transform = composeTransform(
            translate,
            shared.rotate.value_or(0.0f),
            shared.scale.value_or(simd_float2{1.0f, 1.0f})
        );
        tree.markDirty(&node, DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::Rotate>(RenderTree& tree, TreeNode& node, float rotate) {
        auto& shared = node.shared;
        shared.rotate = rotate;
        shared.transform = composeTransform(
            shared.translate.value_or(simd_float2{0.0f, 0.0f}),
            rotate,
            shared.scale.value_or(simd_float2{1.0f, 1.0f})
        );
        tree.markDirty(&node, DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::Scale>(RenderTree& tree, TreeNode& node, simd_float2 scale) {
        auto& shared = node.shared;
        shared.scale = scale;
        shared.transform = composeTransform(
            shared.translate.value_or(simd_float2{0.0f, 0.0f}),
            shared.rotate.value_or(0.0f),
            scale
        );
        tree.markDirty(&node, DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::TransformOrigin>(RenderTree& tree, TreeNode& node, Size x, Size y) {
        node.shared.transformOriginX = x;
        node.shared.transformOriginY = y;
        tree.markDirty(&node, DirtyBits::PostLayout | DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::Transform>(RenderTree& tree, TreeNode& node, std::optional<simd_float3x3> transform) {
        node.shared.transform = transform;
        tree.markDirty(&node, layoutDirtyBits() | DirtyBits::PaintOrder);
    }

    template <>
    inline void apply<Property::AspectRatio>(RenderTree& tree, TreeNode& node, float width, float height) {
        node.shared.aspectRatio =
            width > 0.0f && height > 0.0f
                ? std::optional<float>{width / height}
                : std::nullopt;
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::TextOverflow>(RenderTree& tree, TreeNode& node, style::TextOverflow textOverflow) {
        node.shared.textOverflow = std::move(textOverflow);
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::TextAlign>(RenderTree& tree, TreeNode& node, std::optional<style::TextAlign> textAlign) {
        node.shared.textAlign = textAlign;
        tree.markDirty(&node, DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Place | DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::Color>(RenderTree& tree, TreeNode& node, std::optional<simd_float4> color) {
        node.shared.color = color;
        tree.markDirty(&node, DirtyBits::Finalize);
        tree.markSubtreeDirty(&node, DirtyBits::Finalize);
    }

    template <>
    inline void apply<Property::Font>(RenderTree& tree, TreeNode& node, std::optional<std::string> font) {
        node.shared.font = std::move(font);
        tree.markDirty(&node, textDirtyBits());
        tree.markSubtreeDirty(&node, DirtyBits::Atomize);
    }

    template <>
    inline void apply<Property::FontSize>(RenderTree& tree, TreeNode& node, std::optional<Size> fontSize) {
        node.shared.fontSize = fontSize;
        tree.markDirty(&node, textDirtyBits());
        tree.markSubtreeDirty(&node, DirtyBits::Atomize);
    }

    template <>
    inline void apply<Property::LineHeight>(RenderTree& tree, TreeNode& node, std::optional<float> lineHeight) {
        node.shared.lineHeight = lineHeight;
        tree.markDirty(&node, textDirtyBits());
    }

    template <>
    inline void apply<Property::WhiteSpace>(RenderTree& tree, TreeNode& node, std::optional<style::WhiteSpace> whiteSpace) {
        node.shared.whiteSpace = whiteSpace;
        tree.markDirty(&node, textDirtyBits());
        tree.markSubtreeDirty(&node, DirtyBits::Atomize);
    }

    template <>
    inline void apply<Property::WordBreak>(RenderTree& tree, TreeNode& node, std::optional<style::WordBreak> wordBreak) {
        node.shared.wordBreak = wordBreak;
        tree.markDirty(&node, textDirtyBits());
    }

    template <>
    inline void apply<Property::Text>(RenderTree& tree, TreeNode& node, std::string text) {
        bool isOldTextWhiteSpace = std::ranges::all_of(*node.shared.text, [](char c) {
            return elements::isTextWhitespace(c);
        });
        bool isNewTextWhiteSpace = std::ranges::all_of(text, [](char c) {
            return elements::isTextWhitespace(c);
        });

        node.shared.text = std::move(text);
        tree.markDirty(&node, textDirtyBits());

        if (isOldTextWhiteSpace != isNewTextWhiteSpace) {
            auto* immediateParent = node.parent;
            auto* logicalParent = immediateParent && immediateParent->metadata.anonymous ? immediateParent->parent : immediateParent;
            tree.markDirty(logicalParent, layoutDirtyBits() | DirtyBits::Fixup);
        }
    }

    template <>
    inline void apply<Property::Source>(RenderTree& tree, TreeNode& node, std::string path) {
        if (node.shared.source) {
            node.shared.source = std::move(path);
        }
        tree.markDirty(&node, layoutDirtyBits());
    }

    template <>
    inline void apply<Property::AnimateWidth>(RenderTree& tree, TreeNode& node, Size target, double duration, animation::Easing easing, std::optional<Size> from) {
        auto& manager = tree.animationManager;
        Size initial = from.value_or(manager.width(node.animations[animation::Animatable::Width], node.shared.width));

        if (initial.unit == target.unit) {
            node.animations.set(animation::Animatable::Width, {manager.now, manager.now + duration, easing, initial});
        } else {
            node.animations.reset(animation::Animatable::Width);
        }

        apply<Property::Width>(tree, node, target);
    }

    template <>
    inline void apply<Property::AnimateHeight>(RenderTree& tree, TreeNode& node, Size target, double duration, animation::Easing easing, std::optional<Size> from) {
        auto& manager = tree.animationManager;
        Size initial = from.value_or(manager.height(node.animations[animation::Animatable::Height], node.shared.height));

        if (initial.unit == target.unit) {
            node.animations.set(animation::Animatable::Height, {manager.now, manager.now + duration, easing, initial});
        } else {
            node.animations.reset(animation::Animatable::Height);
        }

        apply<Property::Height>(tree, node, target);
    }

    template <>
    inline void apply<Property::AnimateTranslate>(RenderTree& tree, TreeNode& node, simd_float2 target, double duration, animation::Easing easing, std::optional<simd_float2> from) {
        auto& manager = tree.animationManager;
        simd_float2 initial = from.value_or(manager.transform(node.animations[animation::Animatable::Translate], node.getTransform()).columns[2].xy);

        node.animations.set(animation::Animatable::Translate, {manager.now, manager.now + duration, easing, initial});

        apply<Property::Translate>(tree, node, target);
    }

    template <>
    inline void apply<Property::AnimateOpacity>(RenderTree& tree, TreeNode& node, float target, double duration, animation::Easing easing, std::optional<float> from) {
        auto& manager = tree.animationManager;
        float initial = from.value_or(manager.opacity(node.animations[animation::Animatable::Opacity], node.shared.opacity));

        node.animations.set(animation::Animatable::Opacity, {manager.now, manager.now + duration, easing, initial});

        apply<Property::Opacity>(tree, node, target);
    }

    template <>
    inline void apply<Property::AnimateBackgroundColor>(RenderTree& tree, TreeNode& node, simd_float4 target, double duration, animation::Easing easing, std::optional<simd_float4> from) {
        auto& manager = tree.animationManager;
        simd_float4 initial = from.value_or(manager.color(node.animations[animation::Animatable::BackgroundColor], node.shared.backgroundColor));

        node.animations.set(animation::Animatable::BackgroundColor, {manager.now, manager.now + duration, easing, initial});

        apply<Property::BackgroundColor>(tree, node, target);
    }

    template <>
    inline void apply<Property::AnimateColor>(RenderTree& tree, TreeNode& node, simd_float4 target, double duration, animation::Easing easing, std::optional<simd_float4> from) {
        auto& manager = tree.animationManager;
        simd_float4 initial = from.value_or(manager.color(node.animations[animation::Animatable::Color], node.getColor()));

        node.animations.set(animation::Animatable::Color, {manager.now, manager.now + duration, easing, initial});

        apply<Property::Color>(tree, node, std::optional<simd_float4>{target});
    }

    void setProperty(RenderTree& tree, TreeNode& node, Property property, const std::vector<messages::Operand>& operands);
    void unsetProperty(RenderTree& tree, TreeNode& node, Property property);
    std::vector<messages::Operand> readProperty(const NodeSnapshot& node, Property property);
}
