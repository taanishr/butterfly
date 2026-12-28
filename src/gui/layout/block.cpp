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
    ElementLayout LayoutEngine::layoutBlockOutOfFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult) {

        BlockState lr;
        lr.outOfFlow = true;

        auto margins = constraints.resolvedMargins;

        PositionResolutionContext pctx {
            .currentCursor = currentCursor,
            .constraints = constraints,
            .layoutInput = layoutInput,
            .sizeResult = sizeResult,
            .margins = margins
        };

        simd_float2 position = resolvePosition(pctx);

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
            .x = position.x,
            .y = position.y,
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
            position
        };
        lr.siblingCursor = currentCursor;

        Constraints childConstraints {
            .origin = {0, 0},
            .cursor = {0, 0},
            .availableWidth = sizeResult.innerSize.width,
            .availableHeight = sizeResult.innerSize.height,
            .frameInfo = constraints.frameInfo
        };

        if (constraints.inheritedProperties.direction == Direction::rtl) {
            childConstraints.cursor.x = computedInnerWidth;
        }

        return ElementLayout {
            .layout = std::move(lr),
            .childConstraints = std::move(childConstraints)
        };
    }

    // relative, block/inline
    ElementLayout LayoutEngine::layoutBlockNormalFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult) {
        BlockState lr;
        Constraints childConstraints;

        lr.outOfFlow = false;

        auto margins = constraints.resolvedMargins;

        PositionResolutionContext pctx {
            .currentCursor = currentCursor,
            .constraints = constraints,
            .layoutInput = layoutInput,
            .sizeResult = sizeResult,
            .margins = margins
        };
        simd_float2 startingPos = resolvePosition(pctx);

        simd_float2 newCursor {startingPos};
        
        // local cursor
        childConstraints.cursor.x = 0;
        childConstraints.cursor.y = 0;

        // globalish cursor?
        childConstraints.origin = childConstraints.cursor;

        // frame info
        childConstraints.frameInfo = constraints.frameInfo;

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
            startingPos.x,
            startingPos.y,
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
            startingPos
        };

        childConstraints.availableWidth = sizeResult.innerSize.width;
        childConstraints.availableHeight = sizeResult.innerSize.height;

        newCursor.y += fragment.computedBox.height;
        newCursor.x = constraints.origin.x;

        if (constraints.inheritedProperties.direction == Direction::rtl) {
            childConstraints.cursor.x = computedInnerWidth;

            if (std::holds_alternative<float>(constraints.availableWidth)) {
                newCursor.x += std::get<float>(constraints.availableWidth);
            }
        }

        lr.siblingCursor = newCursor;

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
        bool mutate, std::unordered_map<size_t, SizeResult>& sizeCache
    ) {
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
        auto inlineFormatting = tree::buildInlineBoxes(tree, node, frameInfo, childConstraints, sizeRequest, inlineSizing, sizeCache);

        if (inlineFormatting->intrinsicSizes) {
            intrinsicResult = *inlineFormatting->intrinsicSizes;
        }

        for (uint64_t i = 0; i < node->children.size(); ++i) {
            auto child = node->children[i].get();

            if (child->getDisplay() == Display::None) {
                continue;
            }

            childConstraints.inlineFormatting = {};

            if (inlineFormatting->nodeFragments.contains(child->id)) {
                childConstraints.inlineFormatting = {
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

            auto childOutput = tree.layoutRecursive(child, frameInfo, childConstraints, mutate, std::nullopt, sizeRequest.intrinsicWidthRequest, sizeRequest.intrinsicHeightRequest);

            std::visit([&](const auto& childLayout) {
                if (!childLayout.outOfFlow) {
                    if (sizeRequest.resolvingIntrinsicWidth) {
                        const auto& margins = child->preLayout->resolvedMargins;
                        intrinsicResult->minimum = std::max(intrinsicResult->minimum, margins.left + childOutput.intrinsicSizes->minimum + margins.right);
                        intrinsicResult->maximum = std::max(intrinsicResult->maximum, margins.left + childOutput.intrinsicSizes->maximum + margins.right);
                    }

                    if (sizeRequest.resolvingIntrinsicHeight) {
                        float childOffset = childConstraints.cursor.y - childConstraints.origin.y;
                        intrinsicResult->minimum = std::max(intrinsicResult->minimum, childOffset + childOutput.intrinsicSizes->minimum);
                        intrinsicResult->maximum = std::max(intrinsicResult->maximum, childOffset + childOutput.intrinsicSizes->maximum);
                    }

                    childConstraints.cursor = childLayout.siblingCursor;
                    childConstraints.edgeIntent = childLayout.edgeIntent;
                    childConstraints.prevInlineHeight = childLayout.prevInlineHeight;

                }
            }, childOutput.layout);
        }

        if (sizeRequest.resolvingIntrinsicWidth) {
            return resolveContributionWidth(*intrinsicResult, sizeResult);
        }

        if (sizeRequest.resolvingIntrinsicHeight) {
            IntrinsicSizes contribution = resolveContributionHeight(*intrinsicResult, sizeResult);

            if (!state.outOfFlow && !std::holds_alternative<float>(sizeResult.borderBoxSize.height)) {
                state.siblingCursor.y += contribution.maximum;
            }

            return contribution;
        }

        return intrinsicResult;
    }

}
