//
//  inline.cpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#include "layout.hpp"
#include "gui/rendering/fragment_types.hpp"
#include "common/overloaded.hpp"
#include "sizing.hpp"
#include "gui/tree/render_tree.hpp"
#include "gui/tree/tree_node.hpp"
#include "gui/context/context_manager.hpp"
#include <algorithm>
#include <optional>
#include <simd/vector_types.h>


namespace layout {
    ElementLayout LayoutEngine::layoutInlineNormalFlow(
        Constraints& constraints,
        const FlowCursor& flow,
        const InlineFormattingInput& inlineFormatting,
        LayoutInput& layoutInput,
        const ResolvedMargins& margins,
        Atomized& atomized,
        const SizeResult& sizeResult
    ) {
        InlineState lr;
        lr.outOfFlow = false;
        lr.inlineFormatting = inlineFormatting;

        std::vector<simd_float2> atomOffsets(atomized.atoms.size());

        simd_float2 newCursor = flow.cursor;
        simd_float2 siblingCursor = newCursor;

        float totalHeight = 0;
        float totalWidth = 0;
        float currentTotalWidth = 0;

        bool isLtr = constraints.inheritedProperties.direction == Direction::ltr;
        size_t prevLineBoxIndex = -1;
        auto lineFragments = inlineFormatting.lineFragments();
        auto lineBoxes = inlineFormatting.lineBoxes();

        if (flow.edgeIntent.edgeDisplayMode == Display::Inline && !lineFragments.empty() && inlineFormatting.fragments.start > 0) {
            const auto& previousFragment = inlineFormatting.context->fragments[inlineFormatting.fragments.start - 1];
            prevLineBoxIndex = previousFragment.lineBoxIndex;
        }

        lr.prevInlineHeight = flow.prevInlineHeight;

        Constraints childConstraints = constraints;
        lr.childFlow = flow;
        lr.childFlow.edgeIntent = {
            .edgeDisplayMode = Display::Inline,
            .collapsable = false,
        };

        const auto metrics = gui::ContextManager::getContext().glyphCache.metrics(
            constraints.inheritedProperties.font,
            constraints.inheritedProperties.fontSize.resolveOr(Size::px(0.0f)));

        const auto* resolvedPaddingTop = std::get_if<float>(&sizeResult.padding.top);
        const auto* resolvedPaddingRight = std::get_if<float>(&sizeResult.padding.right);
        const auto* resolvedPaddingBottom = std::get_if<float>(&sizeResult.padding.bottom);
        const auto* resolvedPaddingLeft = std::get_if<float>(&sizeResult.padding.left);
        const auto* resolvedBorderTop = std::get_if<float>(&sizeResult.border.top);
        const auto* resolvedBorderRight = std::get_if<float>(&sizeResult.border.right);
        const auto* resolvedBorderBottom = std::get_if<float>(&sizeResult.border.bottom);
        const auto* resolvedBorderLeft = std::get_if<float>(&sizeResult.border.left);

        size_t fragmentIdx = 0;
        for (auto it = lineFragments.begin(); it != lineFragments.end(); ++it, ++fragmentIdx) {
            const LineFragment& fragment = *it;

            if (fragment.kind == InlineFlowKind::Block) {
                if (prevLineBoxIndex != -1) {
                    newCursor.y += lineBoxes[prevLineBoxIndex].height;
                }

                newCursor.y += fragment.height;
                totalHeight += fragment.height;
                totalWidth = std::max(currentTotalWidth, totalWidth);
                currentTotalWidth = 0;
                prevLineBoxIndex = -1;
                continue;
            }

            const auto& lineBox = lineBoxes[fragment.lineBoxIndex];
            float offset = fragment.offset;
            float lineOffset = 0.0f;
            bool definiteAvailableWidth = std::holds_alternative<float>(constraints.availableWidth);
            float availableWidth = definiteAvailableWidth
                ? std::get<float>(constraints.availableWidth)
                : 0.0f;
            switch (constraints.inheritedProperties.textAlign) {
                case TextAlign::Start:
                    lineOffset = isLtr || !definiteAvailableWidth ? 0.0f : availableWidth - lineBox.width;
                    break;
                case TextAlign::Left:
                    break;
                case TextAlign::Center:
                    lineOffset = !definiteAvailableWidth ? 0.0f : (availableWidth - lineBox.width) / 2.0f;
                    break;
                case TextAlign::Right:
                    lineOffset = !definiteAvailableWidth ? 0.0f : availableWidth - lineBox.width;
                    break;
            }
            float startingX = flow.origin.x + lineOffset + offset;

            newCursor.x = startingX;
            siblingCursor.x = isLtr ? startingX + fragment.width + fragment.trailingMargin : startingX - fragment.trailingMargin;

            if (fragmentIdx == 0 && flow.edgeIntent.edgeDisplayMode != Display::Inline) {
                if (flow.edgeIntent.collapsable) {
                    newCursor.y += std::max(margins.top, flow.edgeIntent.intent);
                } else {
                    newCursor.y += margins.top + flow.edgeIntent.intent;
                }
            }

            // did we move to a new line
                // true if indices dont match and the line box index is -1
                // including on first line
            if (fragment.lineBoxIndex != prevLineBoxIndex && prevLineBoxIndex != -1) 
            {
                newCursor.y += lineBoxes[prevLineBoxIndex].height;
                newCursor.x = startingX;
                totalWidth = std::max(currentTotalWidth, totalWidth);
                currentTotalWidth = 0;
            }

            // do we need a new box fragment
                // true on every line and true when we're the starting fragments
            if (it == lineFragments.begin() || fragment.lineBoxIndex != prevLineBoxIndex) {
                totalHeight += lineBox.height;

                BoxFragment boxFragment;
                boxFragment.computedBox.x = startingX;
                boxFragment.brokenLeft = true;
                boxFragment.brokenRight = true;
                boxFragment.computedInnerBox.y = newCursor.y + lineBox.ascent - metrics.ascent;
                boxFragment.computedInnerBox.height = metrics.ascent + metrics.descent;
                lr.boxFragments.push_back(boxFragment);
            }

            if (fragment.elementIndex == inlineFormatting.owner) {
                switch (fragment.kind) {
                    case InlineFlowKind::Atomic: {
                        auto& boxFragment = lr.boxFragments.back();
                        boxFragment.brokenLeft = false;
                        boxFragment.brokenRight = false;
                        boxFragment.computedInnerBox.y = newCursor.y + lineBox.ascent - fragment.ascent;
                        boxFragment.computedInnerBox.height = fragment.height;

                        if (resolvedPaddingTop) {
                            boxFragment.computedInnerBox.y += *resolvedPaddingTop;
                            boxFragment.computedInnerBox.height -= *resolvedPaddingTop;
                        }

                        if (resolvedBorderTop) {
                            boxFragment.computedInnerBox.y += *resolvedBorderTop;
                            boxFragment.computedInnerBox.height -= *resolvedBorderTop;
                        }

                        if (resolvedPaddingBottom) {
                            boxFragment.computedInnerBox.height -= *resolvedPaddingBottom;
                        }

                        if (resolvedBorderBottom) {
                            boxFragment.computedInnerBox.height -= *resolvedBorderBottom;
                        }
                        break;
                    }
                    case InlineFlowKind::Open: {
                        if (it == lineFragments.begin()) {
                            if (isLtr) {
                                lr.boxFragments.back().brokenLeft = false;
                            } else {
                                lr.boxFragments.back().brokenRight = false;
                            }
                        }
                        lr.childFlow.cursor = {siblingCursor.x, newCursor.y};
                        lr.childFlow.prevInlineHeight = lineBox.height;
                        break;
                    }
                    case InlineFlowKind::Close: {
                        if (std::next(it) == lineFragments.end()) {
                            if (isLtr) {
                                lr.boxFragments.back().brokenRight = false;
                            } else {
                                lr.boxFragments.back().brokenLeft = false;
                            }
                        }
                        break;
                    }
                    default: {
                        break;
                    }
                }
            }

            auto& lineBoxFragment = lr.boxFragments.back().computedBox;
            const float lineBoxFragmentEnd = std::max(lineBoxFragment.x + lineBoxFragment.width, startingX + fragment.width);
            lineBoxFragment.x = std::min(lineBoxFragment.x, startingX);
            lineBoxFragment.width = lineBoxFragmentEnd - lineBoxFragment.x;

            // figure out how to clean up this split
            if (fragment.elementIndex == inlineFormatting.owner) {
                size_t atomIndex = fragment.atomStart;
                for (size_t i = 0; i < fragment.atomCount && atomIndex < atomized.atoms.size(); ++i, ++atomIndex) {
                    auto& atom = atomized.atoms[atomIndex];

                    atomOffsets[atomIndex] = newCursor + simd_float2{0.0f, lineBox.ascent - atom.ascent};
                    newCursor.x += atom.width;
                }
            }

            currentTotalWidth += fragment.width;

            lr.prevInlineHeight = lineBox.height;
            prevLineBoxIndex = fragment.lineBoxIndex;
        }

        totalWidth = std::max(currentTotalWidth, totalWidth);

        for (auto& boxFragment : lr.boxFragments) {
            boxFragment.computedPaddingBox.x = boxFragment.computedBox.x;
            boxFragment.computedPaddingBox.width = boxFragment.computedBox.width;
            boxFragment.computedPaddingBox.y = boxFragment.computedInnerBox.y;
            boxFragment.computedPaddingBox.height = boxFragment.computedInnerBox.height;

            if (!boxFragment.brokenLeft && resolvedBorderLeft) {
                boxFragment.computedPaddingBox.x += *resolvedBorderLeft;
                boxFragment.computedPaddingBox.width -= *resolvedBorderLeft;
            }

            if (!boxFragment.brokenRight && resolvedBorderRight) {
                boxFragment.computedPaddingBox.width -= *resolvedBorderRight;
            }

            if (resolvedPaddingTop) {
                boxFragment.computedPaddingBox.y -= *resolvedPaddingTop;
                boxFragment.computedPaddingBox.height += *resolvedPaddingTop;
            }

            if (resolvedPaddingBottom) {
                boxFragment.computedPaddingBox.height += *resolvedPaddingBottom;
            }

            boxFragment.computedInnerBox.x = boxFragment.computedPaddingBox.x;
            boxFragment.computedInnerBox.width = boxFragment.computedPaddingBox.width;

            if (!boxFragment.brokenLeft && resolvedPaddingLeft) {
                boxFragment.computedInnerBox.x += *resolvedPaddingLeft;
                boxFragment.computedInnerBox.width -= *resolvedPaddingLeft;
            }

            if (!boxFragment.brokenRight && resolvedPaddingRight) {
                boxFragment.computedInnerBox.width -= *resolvedPaddingRight;
            }

            boxFragment.computedBox.y = boxFragment.computedPaddingBox.y;
            boxFragment.computedBox.height = boxFragment.computedPaddingBox.height;

            if (resolvedBorderTop) {
                boxFragment.computedBox.y -= *resolvedBorderTop;
                boxFragment.computedBox.height += *resolvedBorderTop;
            }

            if (resolvedBorderBottom) {
                boxFragment.computedBox.height += *resolvedBorderBottom;
            }
        }

        float minWidth = totalWidth;
        auto minLineFragments = inlineFormatting.minLineFragments();
        if (!minLineFragments.empty()) {
            minWidth = 0.0f;
            float currentWidth = 0.0f;
            size_t prevIndex = -1;
            for (const LineFragment& fragment : minLineFragments) {
                if (fragment.lineBoxIndex != prevIndex && prevIndex != -1) {
                    minWidth = std::max(currentWidth, minWidth);
                    currentWidth = 0.0f;
                }

                currentWidth += fragment.width;

                prevIndex = fragment.lineBoxIndex;
            }
            minWidth = std::max(currentWidth, minWidth);
        }

        float maxWidth = totalWidth;
        auto maxLineFragments = inlineFormatting.maxLineFragments();
        if (!maxLineFragments.empty()) {
            maxWidth = 0.0f;
            float currentWidth = 0.0f;
            size_t prevIndex = -1;
            for (const LineFragment& fragment : maxLineFragments) {
                if (fragment.lineBoxIndex != prevIndex && prevIndex != -1) {
                    maxWidth = std::max(currentWidth, maxWidth);
                    currentWidth = 0.0f;
                }

                currentWidth += fragment.width;

                prevIndex = fragment.lineBoxIndex;
            }
            maxWidth = std::max(currentWidth, maxWidth);
        }

        lr.widthIntrinsicSizes = IntrinsicSizes {.minimum = minWidth, .maximum = maxWidth};
        lr.heightIntrinsicSizes = IntrinsicSizes {.minimum = totalHeight, .maximum = totalHeight};

        lr.atomOffsets = atomOffsets;

        siblingCursor.y = newCursor.y;
        lr.siblingCursor = siblingCursor;

        lr.edgeIntent = {
            .edgeDisplayMode = Display::Inline,
            .collapsable = false,
        };

        return ElementLayout {
            .layout = std::move(lr),
            .childConstraints = std::move(childConstraints)
        };
    }

    ElementLayout LayoutEngine::layoutInlineOutOfFlow(Constraints& constraints, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult) {
        InlineState lr;
        lr.outOfFlow = true;
        if (inlineFormatting) {
            lr.inlineFormatting = *inlineFormatting;
        }

        std::vector<simd_float2> atomOffsets(atomized.atoms.size());

        simd_float2 newCursor {0.0f, 0.0f};
        float originX = 0.0f;

        float lineHeight = 0;
        float totalHeight = 0;
        float totalWidth = 0;
        float currentTotalWidth = 0;
        float minX = 0.0f;
        float maxX = 0.0f;
        float minContentX = 0.0f;
        float maxContentX = 0.0f;
        float minY = 0.0f;

        bool isLtr = constraints.inheritedProperties.direction == Direction::ltr;
        size_t prevLineBoxIndex = -1;

        static const InlineFormattingInput emptyInline{};
        const auto& fmt = inlineFormatting ? *inlineFormatting : emptyInline;
        auto lineFragments = fmt.lineFragments();
        auto lineBoxes = fmt.lineBoxes();
        for (auto it = lineFragments.begin(); it != lineFragments.end(); ++it) {
            const LineFragment& fragment = *it;

            const auto& lineBox = lineBoxes[fragment.lineBoxIndex];
            float offset = fragment.offset;
            float lineOffset = 0.0f;
            bool definiteAvailableWidth = std::holds_alternative<float>(constraints.availableWidth);
            float availableWidth = definiteAvailableWidth
                ? std::get<float>(constraints.availableWidth)
                : 0.0f;
            switch (constraints.inheritedProperties.textAlign) {
                case TextAlign::Start:
                    lineOffset = isLtr || !definiteAvailableWidth ? 0.0f : availableWidth - lineBox.width;
                    break;
                case TextAlign::Left:
                    break;
                case TextAlign::Center:
                    lineOffset = !definiteAvailableWidth ? 0.0f : (availableWidth - lineBox.width) / 2.0f;
                    break;
                case TextAlign::Right:
                    lineOffset = !definiteAvailableWidth ? 0.0f : availableWidth - lineBox.width;
                    break;
            }
            float startingX = originX + lineOffset + offset;

            newCursor.x = startingX;

            if (it == lineFragments.begin()) {
                minX = startingX;
                maxX = startingX;
                minContentX = startingX;
                maxContentX = startingX;
            }

            minContentX = std::min(minContentX, startingX);
            maxContentX = std::max(maxContentX, startingX + fragment.width);

            minX = std::min(minX, startingX);
            maxX = std::max(maxX, startingX + fragment.width);

            if (fragment.lineBoxIndex != prevLineBoxIndex &&
                prevLineBoxIndex != -1
            ) {
                newCursor.y += lineHeight;
                totalHeight += lineHeight;
                lineHeight = 0;
                newCursor.x = startingX;
                totalWidth = std::max(currentTotalWidth, totalWidth);
                currentTotalWidth = 0;
            }


            size_t atomIndex = fragment.atomStart;
            for (size_t i = 0; i < fragment.atomCount && atomIndex < atomized.atoms.size(); ++i, ++atomIndex) {
                auto& atom = atomized.atoms[atomIndex];

                atomOffsets[atomIndex] = newCursor + simd_float2{0.0f, lineBox.ascent - atom.ascent};
                newCursor.x += atom.width;
            }
            lineHeight = lineBox.height;

            currentTotalWidth += fragment.width;

            prevLineBoxIndex = fragment.lineBoxIndex;
        }

        totalHeight += lineHeight;
        totalWidth = std::max(currentTotalWidth, totalWidth);

        const auto* resolvedPaddingTop = std::get_if<float>(&sizeResult.padding.top);
        const auto* resolvedPaddingBottom = std::get_if<float>(&sizeResult.padding.bottom);

        BoxFragment fragment;
        fragment.computedBox = {
            minX,
            minY,
            maxX - minX,
            totalHeight
        };

        if (resolvedPaddingTop) {
            fragment.computedBox.y -= *resolvedPaddingTop;
            fragment.computedBox.height += *resolvedPaddingTop;
        }

        if (resolvedPaddingBottom) {
            fragment.computedBox.height += *resolvedPaddingBottom;
        }

        fragment.computedPaddingBox = fragment.computedBox;

        fragment.computedInnerBox = {
            minContentX,
            minY,
            maxContentX - minContentX,
            totalHeight
        };

        lr.boxFragments = {fragment};

        lr.widthIntrinsicSizes = IntrinsicSizes {.minimum = totalWidth, .maximum = totalWidth};
        lr.heightIntrinsicSizes = IntrinsicSizes {.minimum = totalHeight, .maximum = totalHeight};

        lr.atomOffsets = atomOffsets;

        return ElementLayout {
            .layout = std::move(lr),
            .childConstraints = {}
        };
    }

    std::optional<IntrinsicSizes> inlinePass(
        tree::RenderTree& tree, tree::TreeNode* node, const FrameInfo& frameInfo, InlineState& state,
        Constraints childConstraints, const SizeRequest& sizeRequest,
        bool mutate, std::unordered_map<size_t, SizeResult>& sizeCache
    ) {
        std::optional<IntrinsicSizes> intrinsicResult;

        auto inlineFormatting = state.inlineFormatting.context;
        FlowCursor flow = state.childFlow;
        const bool isLtr = childConstraints.inheritedProperties.direction == Direction::ltr;

        for (uint64_t i = 0; i < node->children.size(); ++i) {
            auto child = node->children[i].get();

            if (child->getDisplay() == Display::None) {
                continue;
            }

            InlineFormattingInput childInlineFormatting{};
            const FlowCursor* childFlowPtr = nullptr;
            const InlineFormattingInput* childInlinePtr = nullptr;

            if (child->getDisplay() == Display::Inline) {
                childFlowPtr = &flow;
                if (inlineFormatting && inlineFormatting->nodeFragments.contains(child->id)) {
                    childInlineFormatting = {
                        .context = inlineFormatting,
                        .owner = child->id,
                        .fragments = inlineFormatting->nodeFragments.at(child->id),
                        .minFragments = inlineFormatting->minNodeFragments.empty()
                            ? InlineFragmentRange{}
                            : inlineFormatting->minNodeFragments.at(child->id),
                        .maxFragments = inlineFormatting->maxNodeFragments.empty()
                            ? InlineFragmentRange{}
                            : inlineFormatting->maxNodeFragments.at(child->id),
                    };
                }
                childInlinePtr = &childInlineFormatting;
            }

            auto childOutput = tree.layoutRecursive(
                child,
                frameInfo,
                childConstraints,
                mutate,
                std::nullopt,
                sizeRequest.intrinsicWidthRequest,
                sizeRequest.intrinsicHeightRequest,
                childFlowPtr,
                childInlinePtr
            );

            const auto& margins = child->preLayout->resolvedMargins;
            const auto childInput = toLayoutInput(child->shared, child->getDisplay());

            std::visit(Overloaded{
                [&](const BlockState& childLayout) {
                    const simd_float2 childPos = resolvePosition(PositionResolutionContext {
                        .flow = flow,
                        .constraints = childConstraints,
                        .layoutInput = childInput,
                        .sizeResult = childOutput.sizeResult,
                        .margins = margins,
                    });

                    if (mutate) {
                        tree::setNodeLocalOffset(child, childPos);
                    }

                    if (!childLayout.outOfFlow) {
                        float childHeight = 0.0f;
                        if (const auto* h = std::get_if<float>(&childOutput.sizeResult.borderBoxSize.height)) {
                            childHeight = *h;
                        } else if (sizeRequest.resolvingIntrinsicHeight && childOutput.intrinsicSizes) {
                            childHeight = childOutput.intrinsicSizes->maximum;
                        }

                        flow.cursor.y = childPos.y + childHeight;
                        flow.cursor.x = flow.origin.x;
                        if (!isLtr) {
                            if (const auto* availW = std::get_if<float>(&childConstraints.availableWidth)) {
                                flow.cursor.x += *availW;
                            }
                        }
                        flow.edgeIntent = childLayout.edgeIntent;
                        flow.prevInlineHeight = childLayout.prevInlineHeight;

                        state.siblingCursor = flow.cursor;
                        state.edgeIntent = flow.edgeIntent;
                        state.prevInlineHeight = flow.prevInlineHeight;
                    }
                },
                [&](const InlineState& childLayout) {
                    if (childLayout.outOfFlow) {
                        const simd_float2 childPos = resolvePosition(PositionResolutionContext {
                            .flow = flow,
                            .constraints = childConstraints,
                            .layoutInput = childInput,
                            .sizeResult = childOutput.sizeResult,
                            .margins = margins,
                        });
                        if (mutate) {
                            tree::setNodeLocalOffset(child, childPos);
                        }
                        return;
                    }

                    flow.cursor = childLayout.siblingCursor;
                    flow.edgeIntent = childLayout.edgeIntent;
                    flow.prevInlineHeight = childLayout.prevInlineHeight;

                    state.siblingCursor = flow.cursor;
                    state.edgeIntent = flow.edgeIntent;
                    state.prevInlineHeight = flow.prevInlineHeight;
                }
            }, childOutput.layout);
        }

        if (sizeRequest.resolvingIntrinsicWidth || sizeRequest.resolvingIntrinsicHeight) {
            intrinsicResult = IntrinsicSizes{};
        }

        if (state.widthIntrinsicSizes) {
            if (sizeRequest.resolvingIntrinsicWidth) {
                intrinsicResult = *state.widthIntrinsicSizes;
            }
        }

        if (state.heightIntrinsicSizes) {
            if (sizeRequest.resolvingIntrinsicHeight) {
                intrinsicResult = *state.heightIntrinsicSizes;
            }
        }

        return intrinsicResult;
    }

}
