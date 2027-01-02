//
//  resolver.cpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#include "layout.hpp"
#include "gui/rendering/fragment_types.hpp"
#include "common/overloaded.hpp"
#include "sizing.hpp"
#include <algorithm>
#include <optional>
#include <simd/vector_types.h>

namespace layout {

    simd_float2 resolvePosition(const PositionResolutionContext& ctx) {
        simd_float2 resolvedPosition = ctx.flow.cursor;

        switch (ctx.layoutInput.position) {
            case layout::Position::Fixed:
            case layout::Position::Absolute: {
                bool isLtr = ctx.constraints.inheritedProperties.direction == Direction::ltr;

                float startingX = ctx.flow.cursor.x;
                float startingY = ctx.flow.cursor.y;

                float width = std::holds_alternative<float>(ctx.sizeResult.borderBoxSize.width)
                    ? std::get<float>(ctx.sizeResult.borderBoxSize.width)
                    : 0.0f;

                switch (ctx.layoutInput.display) {
                    case layout::Display::Flex:
                    case layout::Display::Grid:
                    case layout::Display::Block: {
                        if (ctx.flow.edgeIntent.edgeDisplayMode == Display::Inline) {
                            startingY += ctx.flow.prevInlineHeight;
                        } else if (ctx.flow.edgeIntent.edgeDisplayMode == Display::Block) {
                            startingY += ctx.flow.edgeIntent.intent;
                        }
                        startingY += ctx.margins.top;

                        startingX = ctx.flow.origin.x;
                        if (isLtr) {
                            startingX += ctx.margins.left;
                        } else {
                            if (std::holds_alternative<float>(ctx.constraints.availableWidth)) {
                                startingX += std::get<float>(ctx.constraints.availableWidth) - width - ctx.margins.right;
                            }
                        }
                        break;
                    }
                    case layout::Display::Inline: {
                        if (ctx.flow.edgeIntent.edgeDisplayMode == Display::Block) {
                            startingY += ctx.flow.edgeIntent.intent;
                        }
                        startingY += ctx.margins.top;

                        if (isLtr) {
                            startingX += ctx.margins.left;
                        } else {
                            startingX -= width + ctx.margins.right;
                        }
                        break;
                    }
                    default:
                        break;
                }

                resolvedPosition = {startingX, startingY};
                break;
            }
            case layout::Position::Relative:
            case layout::Position::Sticky:
            case layout::Position::Static: {
                switch (ctx.layoutInput.computedDisplay) {
                    case layout::Display::Flex:
                    case layout::Display::Grid:
                    case layout::Display::Block: {
                        float startingX = ctx.flow.origin.x;
                        float startingY = ctx.flow.cursor.y;

                        bool isLtr = ctx.constraints.inheritedProperties.direction == Direction::ltr;

                        if (ctx.flow.edgeIntent.edgeDisplayMode == Display::Inline) {
                            startingY += ctx.flow.prevInlineHeight;
                        } else if (ctx.flow.edgeIntent.edgeDisplayMode == Display::Block) {
                            if (ctx.flow.edgeIntent.collapsable && !ctx.layoutInput.marginTop.isAuto()) {
                                startingY += std::max(ctx.flow.edgeIntent.intent, ctx.margins.top);
                            } else {
                                startingY += ctx.flow.edgeIntent.intent + ctx.margins.top;
                            }
                        }

                        if (isLtr) {
                            startingX += ctx.margins.left;
                        } else {
                            if (std::holds_alternative<float>(ctx.constraints.availableWidth)) {
                                float availableWidth = std::get<float>(ctx.constraints.availableWidth);
                                float width = std::holds_alternative<float>(ctx.sizeResult.borderBoxSize.width)
                                    ? std::get<float>(ctx.sizeResult.borderBoxSize.width)
                                    : availableWidth;
                                startingX = ctx.flow.origin.x + availableWidth - width - ctx.margins.right;
                            }
                        }

                        resolvedPosition = {startingX, startingY};
                        break;
                    }
                    case layout::Display::Inline: {
                        resolvedPosition = ctx.flow.cursor;
                        break;
                    }
                    default:
                        break;
                }

                break;
            }
            default:
                break;
        }

        return resolvedPosition;
    }

    simd_float2 resolvePosition(const PostLayoutPositionContext& ctx) {
        const auto& constraints = ctx.constraints;
        const auto& li = ctx.layoutInput;
        const auto& bounds = ctx.localBounds;
        const auto& localOffset = ctx.localOffset;
        const auto& margins = ctx.margins;

        switch (li.position) {
            case Position::Fixed:
            case Position::Absolute: {
                const auto& cb = li.position == Position::Fixed
                    ? constraints.fixedContainingBlock
                    : constraints.absoluteContainingBlock;
                const bool isRtl = constraints.inheritedProperties.direction == Direction::rtl;
                const bool leftSet = li.left.has_value() && !li.left->isAuto();
                const bool rightSet = li.right.has_value() && !li.right->isAuto();
                const bool topSet = li.top.has_value() && !li.top->isAuto();
                const bool bottomSet = li.bottom.has_value() && !li.bottom->isAuto();

                float targetX = cb.origin.x + margins.left;
                float targetY = cb.origin.y + margins.top;

                if (!leftSet && !rightSet) {
                    targetX = constraints.containingBlock.origin.x + localOffset.x + bounds.x;
                } else {
                    if (leftSet) {
                        SizeState left = calculateSize(*li.left, cb.width);
                        if (std::holds_alternative<float>(left)) {
                            targetX = cb.origin.x + margins.left + std::get<float>(left);
                        }
                    }
                    if (rightSet && (!leftSet || isRtl)) {
                        SizeState cbWidth = calculateSize(cb.width, std::monostate{});
                        SizeState right = calculateSize(*li.right, cb.width);
                        if (std::holds_alternative<float>(cbWidth) && std::holds_alternative<float>(right)) {
                            targetX = cb.origin.x + std::get<float>(cbWidth) - margins.right - bounds.width - std::get<float>(right);
                        }
                    }
                }

                if (!topSet && !bottomSet) {
                    targetY = constraints.containingBlock.origin.y + localOffset.y + bounds.y;
                } else if (topSet) {
                    SizeState top = calculateSize(*li.top, cb.height);
                    if (std::holds_alternative<float>(top)) {
                        targetY = cb.origin.y + margins.top + std::get<float>(top);
                    }
                } else if (bottomSet) {
                    SizeState cbHeight = calculateSize(cb.height, std::monostate{});
                    SizeState bottom = calculateSize(*li.bottom, cb.height);
                    if (std::holds_alternative<float>(cbHeight) && std::holds_alternative<float>(bottom)) {
                        targetY = cb.origin.y + std::get<float>(cbHeight) - margins.bottom - bounds.height - std::get<float>(bottom);
                    }
                }

                return {targetX - bounds.x, targetY - bounds.y};
            }
            case Position::Relative: {
                simd_float2 delta = constraints.containingBlock.origin + localOffset;

                if (li.top.has_value()) {
                    SizeState top = calculateSize(*li.top, constraints.containingBlock.height);
                    if (std::holds_alternative<float>(top)) {
                        delta.y += std::get<float>(top);
                    }
                } else if (li.bottom.has_value()) {
                    SizeState bottom = calculateSize(*li.bottom, constraints.containingBlock.height);
                    if (std::holds_alternative<float>(bottom)) {
                        delta.y -= std::get<float>(bottom);
                    }
                }

                if (li.left.has_value()) {
                    SizeState left = calculateSize(*li.left, constraints.containingBlock.width);
                    if (std::holds_alternative<float>(left)) {
                        delta.x += std::get<float>(left);
                    }
                } else if (li.right.has_value()) {
                    SizeState right = calculateSize(*li.right, constraints.containingBlock.width);
                    if (std::holds_alternative<float>(right)) {
                        delta.x -= std::get<float>(right);
                    }
                }

                return delta;
            }
            case Position::Sticky: {
                const auto& cb = constraints.containingBlock;
                const float baseX = cb.origin.x + localOffset.x + bounds.x;
                const float baseY = cb.origin.y + localOffset.y + bounds.y;
                float stickyX = baseX;
                float stickyY = baseY;

                auto top = li.top ? calculateSize(*li.top, constraints.scrollport.height) : SizeState{std::monostate{}};
                auto bottom = li.bottom ? calculateSize(*li.bottom, constraints.scrollport.height) : SizeState{std::monostate{}};
                auto left = li.left ? calculateSize(*li.left, constraints.scrollport.width) : SizeState{std::monostate{}};
                auto right = li.right ? calculateSize(*li.right, constraints.scrollport.width) : SizeState{std::monostate{}};

                auto scrollportHeight = calculateSize(constraints.scrollport.height, std::monostate{});
                auto scrollportWidth = calculateSize(constraints.scrollport.width, std::monostate{});

                if (std::holds_alternative<float>(top)) {
                    stickyY = std::max(stickyY, constraints.scrollport.origin.y + std::get<float>(top));
                }

                if (std::holds_alternative<float>(bottom) && std::holds_alternative<float>(scrollportHeight)) {
                    stickyY = std::min(stickyY, constraints.scrollport.origin.y + std::get<float>(scrollportHeight) - std::get<float>(bottom) - bounds.height);
                }

                if (std::holds_alternative<float>(left)) {
                    stickyX = std::max(stickyX, constraints.scrollport.origin.x + std::get<float>(left));
                }

                if (std::holds_alternative<float>(right) && std::holds_alternative<float>(scrollportWidth)) {
                    stickyX = std::min(stickyX, constraints.scrollport.origin.x + std::get<float>(scrollportWidth) - std::get<float>(right) - bounds.width);
                }

                auto containingBlockWidth = calculateSize(cb.width, std::monostate{});
                auto containingBlockHeight = calculateSize(cb.height, std::monostate{});

                if (std::holds_alternative<float>(containingBlockWidth)) {
                    auto resolvedWidth = std::get<float>(containingBlockWidth);
                    auto minimumX = std::min(baseX, cb.origin.x + margins.left);
                    auto maximumX = std::max(baseX, cb.origin.x + resolvedWidth - margins.right - bounds.width);
                    stickyX = std::clamp(stickyX, minimumX, maximumX);
                }

                if (std::holds_alternative<float>(containingBlockHeight)) {
                    auto resolvedHeight = std::get<float>(containingBlockHeight);
                    auto minimumY = std::min(baseY, cb.origin.y + margins.top);
                    auto maximumY = std::max(baseY, cb.origin.y + resolvedHeight - margins.bottom - bounds.height);
                    stickyY = std::clamp(stickyY, minimumY, maximumY);
                }

                return {stickyX - bounds.x, stickyY - bounds.y};
            }
            case Position::Static:
            default:
                return constraints.containingBlock.origin + localOffset;
        }
    }

    // Resolve auto margins for centering
    ResolvedMargins LayoutEngine::resolveAutoMargins(
        const LayoutInput& li,
        const ReplacedAttributes& replacedAttributes,
        const SizeState& availableWidth,
        float contentWidth
    ) {
        ResolvedMargins margins;

        // Vertical margins: auto resolves to 0
        margins.bottom = li.marginBottom.resolveOr(Size::px(0.0f), 0.0f);

        if (replacedAttributes.marginTop.has_value()) {
            auto& replacedMarginTop = *replacedAttributes.marginTop;
            margins.top = replacedMarginTop.resolveOr(Size::px(0.0f), 0.0f);
        }
        else {
            margins.top = li.marginTop.resolveOr(Size::px(0.0f), 0.0f);
        }

        if (replacedAttributes.marginBottom.has_value()) {
            auto replacedMarginBottom = *replacedAttributes.marginBottom;
            margins.bottom = replacedMarginBottom.resolveOr(Size::px(0.0f), 0.0f);
        }
        else {
            margins.bottom = li.marginBottom.resolveOr(Size::px(0.0f), 0.0f);
        }

        // Horizontal margins: check for auto centering
        bool leftAuto = li.marginLeft.isAuto();
        bool rightAuto = li.marginRight.isAuto();

        SizeState calculatedAvailableWidth = calculateSize(availableWidth, std::monostate{});
        SizeState calculatedMarginLeft = calculateSize(li.marginLeft, availableWidth);
        SizeState calculatedMarginRight = calculateSize(li.marginRight, availableWidth);

        float resolvedAvailableWidth = std::holds_alternative<float>(calculatedAvailableWidth)
            ? std::get<float>(calculatedAvailableWidth)
            : 0.0f;
        float resolvedMarginLeft = std::holds_alternative<float>(calculatedMarginLeft)
            ? std::get<float>(calculatedMarginLeft)
            : 0.0f;
        float resolvedMarginRight = std::holds_alternative<float>(calculatedMarginRight)
            ? std::get<float>(calculatedMarginRight)
            : 0.0f;

        if (leftAuto && rightAuto) {
            // Both auto: center horizontally
            float remainingSpace = resolvedAvailableWidth - contentWidth;
            if (remainingSpace > 0) {
                float autoMargin = remainingSpace / 2.0f;
                margins.left = autoMargin;
                margins.right = autoMargin;
            } else {
                // No space: auto resolves to 0
                margins.left = 0.0f;
                margins.right = 0.0f;
            }
        } else if (leftAuto) {
            // Only left auto: push to right (absorb remaining space)
            margins.right = resolvedMarginRight;
            float remainingSpace = resolvedAvailableWidth - contentWidth - margins.right;
            margins.left = std::max(0.0f, remainingSpace);
        } else if (rightAuto) {
            // Only right auto: resolves to 0 (default left alignment)
            margins.left = resolvedMarginLeft;
            margins.right = 0.0f;
        } else {
            // Neither auto: resolve normally
            margins.left = resolvedMarginLeft;
            margins.right = resolvedMarginRight;
        }

        return margins;
    }

}

namespace layout {
    ElementLayout LayoutEngine::resolveOutOfFlow(Constraints& constraints, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult) {
        if (layoutInput.computedDisplay == Display::Block || layoutInput.computedDisplay == Display::Flex || layoutInput.computedDisplay == Display::Grid) {
            return layoutBlockOutOfFlow(constraints, layoutInput, margins, atomized, sizeResult);
        }

        return layoutInlineOutOfFlow(constraints, inlineFormatting, layoutInput, margins, atomized, sizeResult);
    }

    ElementLayout LayoutEngine::resolveNormalFlow(Constraints& constraints, const FlowCursor* flow, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult) {
        if (layoutInput.computedDisplay == Display::Block || layoutInput.computedDisplay == Display::Flex || layoutInput.computedDisplay == Display::Grid) {
            return layoutBlockNormalFlow(constraints, layoutInput, margins, atomized, sizeResult);
        }

        static constexpr FlowCursor emptyFlow{};
        static const InlineFormattingInput emptyInline{};
        return layoutInlineNormalFlow(
            constraints,
            flow ? *flow : emptyFlow,
            inlineFormatting ? *inlineFormatting : emptyInline,
            layoutInput,
            margins,
            atomized,
            sizeResult
        );
    }

    ElementLayout LayoutEngine::resolve(Constraints& constraints, const FlowCursor* flow, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult)
    {
        if (layoutInput.direction.has_value()) {
            constraints.inheritedProperties.direction = *layoutInput.direction;
        }
        if (layoutInput.textAlign.has_value()) {
            constraints.inheritedProperties.textAlign = *layoutInput.textAlign;
        }
        
        
        if (layoutInput.position == Position::Fixed || layoutInput.position == Position::Absolute) {
            return resolveOutOfFlow(constraints, inlineFormatting, layoutInput, margins, atomized, sizeResult);
        }

        return resolveNormalFlow(constraints, flow, inlineFormatting, layoutInput, margins, atomized, sizeResult);
    }
}
