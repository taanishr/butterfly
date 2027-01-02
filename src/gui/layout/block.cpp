//
//  block.cpp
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
#include <algorithm>
#include <optional>
#include <simd/vector_types.h>


namespace layout {
    ElementLayout LayoutEngine::layoutBlockOutOfFlow(Constraints& constraints, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult) {

        BlockState lr;
        lr.outOfFlow = true;

        float computedWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.borderBoxSize.width);

        float computedHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.borderBoxSize.height);
        BoxFragment fragment;
        fragment.computedBox = {
            .x = 0.0f,
            .y = 0.0f,
            .width = computedWidth,
            .height = computedHeight
        };

        float computedPaddingBoxWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.paddingBoxSize.width);

        float computedPaddingBoxHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.paddingBoxSize.height);

        float computedInnerWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.innerSize.width);

        float computedInnerHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.innerSize.height);

        const auto* resolvedBorderLeft = std::get_if<float>(&sizeResult.border.left);
        const auto* resolvedBorderTop = std::get_if<float>(&sizeResult.border.top);
        const auto* resolvedPaddingLeft = std::get_if<float>(&sizeResult.padding.left);
        const auto* resolvedPaddingTop = std::get_if<float>(&sizeResult.padding.top);

        fragment.computedPaddingBox = {
            .x = fragment.computedBox.x,
            .y = fragment.computedBox.y,
            .width = computedPaddingBoxWidth,
            .height = computedPaddingBoxHeight
        };

        if (resolvedBorderLeft) {
            fragment.computedPaddingBox.x += *resolvedBorderLeft;
        }

        if (resolvedBorderTop) {
            fragment.computedPaddingBox.y += *resolvedBorderTop;
        }

        fragment.computedInnerBox = {
            .x = fragment.computedPaddingBox.x,
            .y = fragment.computedPaddingBox.y,
            .width = computedInnerWidth,
            .height = computedInnerHeight
        };

        if (resolvedPaddingLeft) {
            fragment.computedInnerBox.x += *resolvedPaddingLeft;
        }

        if (resolvedPaddingTop) {
            fragment.computedInnerBox.y += *resolvedPaddingTop;
        }

        lr.boxFragments = {fragment};

        lr.atomOffsets = {
            simd_float2{0.0f, 0.0f}
        };

        Constraints childConstraints {
            .availableWidth = sizeResult.innerSize.width,
            .availableHeight = sizeResult.innerSize.height,
        };

        return ElementLayout {
            .layout = std::move(lr),
            .childConstraints = std::move(childConstraints)
        };
    }

    // relative, block/inline
    ElementLayout LayoutEngine::layoutBlockNormalFlow(Constraints& constraints, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult) {
        BlockState lr;
        Constraints childConstraints;

        lr.outOfFlow = false;

        // why does this default to 0.0f?
        // The sizing request is the canonical source of what size something is
        // or if it doesnt have a size, why it isnt sized
        // Meanwhile, the computed box answers: what does the box look like at this moment
        // for a box that is unresolved, it looks like *nothing*
        float computedWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.borderBoxSize.width);

        float computedHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.borderBoxSize.height);

        BoxFragment fragment;
        fragment.computedBox = {
            0.0f,
            0.0f,
            computedWidth,
            computedHeight
        };

        float computedPaddingBoxWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.paddingBoxSize.width);

        float computedPaddingBoxHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.paddingBoxSize.height);

        float computedInnerWidth = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.innerSize.width);

        float computedInnerHeight = std::visit(Overloaded{
            [&](float resolved){ return resolved; },
            [&](auto&) { return 0.0f; }
        }, sizeResult.innerSize.height);

        const auto* resolvedBorderLeft = std::get_if<float>(&sizeResult.border.left);
        const auto* resolvedBorderTop = std::get_if<float>(&sizeResult.border.top);
        const auto* resolvedPaddingLeft = std::get_if<float>(&sizeResult.padding.left);
        const auto* resolvedPaddingTop = std::get_if<float>(&sizeResult.padding.top);

        fragment.computedPaddingBox = {
            .x = fragment.computedBox.x,
            .y = fragment.computedBox.y,
            .width = computedPaddingBoxWidth,
            .height = computedPaddingBoxHeight
        };

        if (resolvedBorderLeft) {
            fragment.computedPaddingBox.x += *resolvedBorderLeft;
        }

        if (resolvedBorderTop) {
            fragment.computedPaddingBox.y += *resolvedBorderTop;
        }

        fragment.computedInnerBox = {
            .x = fragment.computedPaddingBox.x,
            .y = fragment.computedPaddingBox.y,
            .width = computedInnerWidth,
            .height = computedInnerHeight
        };

        if (resolvedPaddingLeft) {
            fragment.computedInnerBox.x += *resolvedPaddingLeft;
        }

        if (resolvedPaddingTop) {
            fragment.computedInnerBox.y += *resolvedPaddingTop;
        }

        lr.boxFragments = {fragment};

        lr.atomOffsets = {
            simd_float2{0.0f, 0.0f}
        };

        childConstraints.availableWidth = sizeResult.innerSize.width;
        childConstraints.availableHeight = sizeResult.innerSize.height;

        // Auto margins don't participate in margin collapse
        lr.edgeIntent = {
            .edgeDisplayMode = Display::Block,
            .intent = margins.bottom,
            .collapsable = !layoutInput.marginBottom.isAuto(),
        };

        return ElementLayout {
            .layout = std::move(lr),
            .childConstraints = std::move(childConstraints)
        };
    }

    std::optional<IntrinsicSizes> blockPass(
        tree::RenderTree& tree, tree::TreeNode* node, const FrameInfo& frameInfo, BlockState& state,
        Constraints childConstraints, const SizeRequest& sizeRequest, const SizeResult& sizeResult,
        bool mutate
    ) {
        if (node->children.empty()) {
            if (sizeRequest.resolvingIntrinsicWidth) {
                return resolveContributionWidth(IntrinsicSizes{}, sizeResult);
            }
            if (sizeRequest.resolvingIntrinsicHeight) {
                return resolveContributionHeight(IntrinsicSizes{}, sizeResult);
            }
            return std::nullopt;
        }

        std::optional<IntrinsicSizes> intrinsicResult;

        if (sizeRequest.resolvingIntrinsicWidth || sizeRequest.resolvingIntrinsicHeight) {
            intrinsicResult = IntrinsicSizes{};
        }

        InlineSizingInput inlineSizing {
            .availableWidth = childConstraints.availableWidth,
            .widthRequest = sizeRequest.intrinsicWidthRequest,
            .trackIntrinsicWidth = sizeRequest.resolvingIntrinsicWidth,
        };

        // right now, minimum & maximum content dont really get set?
        // it only changes for flex/grid/etc...
        // which provide different contributions not based on intrinsic size collection but
        // min and max bounds; this needs to be fixed
        auto inlineFormatting = tree::buildInlineBoxes(tree, node, frameInfo, childConstraints, sizeRequest, inlineSizing);

        if (inlineFormatting->intrinsicSizes) {
            intrinsicResult = *inlineFormatting->intrinsicSizes;
        }

        FlowCursor flow{};
        const bool isLtr = childConstraints.inheritedProperties.direction == Direction::ltr;
        if (!isLtr) {
            if (const auto* innerWidth = std::get_if<float>(&sizeResult.innerSize.width)) {
                flow.cursor.x = *innerWidth;
            }
        }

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
                if (inlineFormatting->nodeFragments.contains(child->id)) {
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
                        if (sizeRequest.resolvingIntrinsicWidth) {
                            intrinsicResult->minimum = std::max(intrinsicResult->minimum, margins.left + childOutput.intrinsicSizes->minimum + margins.right);
                            intrinsicResult->maximum = std::max(intrinsicResult->maximum, margins.left + childOutput.intrinsicSizes->maximum + margins.right);
                        }

                        if (sizeRequest.resolvingIntrinsicHeight) {
                            float childOffset = flow.cursor.y - flow.origin.y;
                            intrinsicResult->minimum = std::max(intrinsicResult->minimum, childOffset + childOutput.intrinsicSizes->minimum);
                            intrinsicResult->maximum = std::max(intrinsicResult->maximum, childOffset + childOutput.intrinsicSizes->maximum);
                        }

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

                    if (sizeRequest.resolvingIntrinsicWidth) {
                        intrinsicResult->minimum = std::max(intrinsicResult->minimum, margins.left + childOutput.intrinsicSizes->minimum + margins.right);
                        intrinsicResult->maximum = std::max(intrinsicResult->maximum, margins.left + childOutput.intrinsicSizes->maximum + margins.right);
                    }

                    if (sizeRequest.resolvingIntrinsicHeight) {
                        float childOffset = flow.cursor.y - flow.origin.y;
                        intrinsicResult->minimum = std::max(intrinsicResult->minimum, childOffset + childOutput.intrinsicSizes->minimum);
                        intrinsicResult->maximum = std::max(intrinsicResult->maximum, childOffset + childOutput.intrinsicSizes->maximum);
                    }

                    flow.cursor = childLayout.siblingCursor;
                    flow.edgeIntent = childLayout.edgeIntent;
                    flow.prevInlineHeight = childLayout.prevInlineHeight;
                }
            }, childOutput.layout);
        }

        if (sizeRequest.resolvingIntrinsicWidth) {
            return resolveContributionWidth(*intrinsicResult, sizeResult);
        }

        if (sizeRequest.resolvingIntrinsicHeight) {
            return resolveContributionHeight(*intrinsicResult, sizeResult);
        }

        return intrinsicResult;
    }

}
