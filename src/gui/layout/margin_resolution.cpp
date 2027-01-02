#include "gui/tree/tree_node.hpp"
#include "gui/rendering/fragment_types.hpp"
#include "sizing.hpp"
#include "layout.hpp"
#include "gui/tree/render_tree.hpp"
#include "gui/text/utf8.hpp"
#include "gui/text/text_shaper.hpp"
#include <algorithm>
#include <any>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <simd/vector_types.h>
#include <string>
#include <unordered_map>
#include <utility>


namespace tree {
    using elements::DescriptorPayload;
    using elements::GetField;
    using elements::RequestTarget;
    using elements::isTextWhitespace;
    using layout::Constraints;
    using layout::LayoutEngine;
    using layout::LayoutInput;
    using layout::LineBox;
    using layout::LineFragment;
    using style::Display;
    using style::Position;
    using style::Size;
    using style::WhiteSpace;
    using style::WordBreak;

    void precomputeMargins(RenderTree& tree, TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints, std::unordered_map<ChainID, CollapsedChain>& collapsedChainMap) {
        layout::ReplacedAttributes replacedAttributes{};

        if (node->preLayout->marginMetadata.topChainId.has_value()) {
            auto topChain = collapsedChainMap[node->preLayout->marginMetadata.topChainId.value()];
            if (topChain.depth > 1) {
                if (node == topChain.root) {
                    replacedAttributes.marginTop = topChain.intent;
                } else {
                    replacedAttributes.marginTop = Size{};
                }
            }
        }

        if (node->preLayout->marginMetadata.bottomChainId.has_value()) {
            auto bottomChain = collapsedChainMap[node->preLayout->marginMetadata.bottomChainId.value()];
            if (bottomChain.depth > 1) {
                if (node == bottomChain.root) {
                    replacedAttributes.marginBottom = bottomChain.intent;
                } else {
                    replacedAttributes.marginBottom = Size{};
                }
            }
        }

        auto position = node->shared.position;
        auto display = node->getDisplay();

        Size marginTop = node->getMarginTop();
        Size marginRight = node->getMarginRight();
        Size marginBottom = node->getMarginBottom();
        Size marginLeft = node->getMarginLeft();

        ResolvedMargins margins{};

        if (position == Position::Static && display == Display::Block) {
            // Block normal flow: use resolveAutoMargins
            // Compute content dimensions from atoms
            float contentWidth = 0;
            float contentHeight = 0;
            for (auto& atom : node->atomized->atoms) {
                contentWidth += atom.width;
                contentHeight = std::max(contentHeight, atom.height);
            }

            SizeState resolvedWidth = calculateSize(tree.animationManager.width(node->animations[animation::Animatable::Width], node->shared.width), constraints.availableWidth);
            if (std::holds_alternative<float>(resolvedWidth)) {
                contentWidth = std::get<float>(resolvedWidth);
            } else if (std::holds_alternative<float>(constraints.availableWidth)) {
                contentWidth = std::get<float>(constraints.availableWidth);
            }

            LayoutInput li{
                .position = position,
                .display = node->shared.display,
                .computedDisplay = display,
                .marginTop = marginTop,
                .marginRight = marginRight,
                .marginBottom = marginBottom,
                .marginLeft = marginLeft,
            };

            margins = LayoutEngine::resolveAutoMargins(li, replacedAttributes, constraints.availableWidth, contentWidth);
        } else {
            margins = {
                .top = marginTop.resolveOr(Size::px(0.0f), 0.0f),
                .right = marginRight.resolveOr(Size::px(0.0f), 0.0f),
                .bottom = marginBottom.resolveOr(Size::px(0.0f), 0.0f),
                .left = marginLeft.resolveOr(Size::px(0.0f), 0.0f),
            };
        }

        const bool hadLayout = node->layout.has_value();
        const ResolvedMargins prevMargins = node->preLayout->resolvedMargins;
        node->preLayout->resolvedMargins = margins;

        if (hadLayout && prevMargins != margins) {
            node->dirtySelf |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            node->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
                ancestor->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            }
            tree.invalidateLayoutCache(node);
        }

        SizeRequest sizeRequest {
            .available = {.width = constraints.availableWidth, .height = constraints.availableHeight},
            .automaticWidth = (position == Position::Absolute || position == Position::Fixed) ? AutomaticSizing::UseContent : AutomaticSizing::UseAvailable,
            .automaticHeight = AutomaticSizing::UseContent,
            .automaticMinimumWidth = AutomaticMinimum::Zero,
            .automaticMinimumHeight = AutomaticMinimum::Zero,
            .intrinsicWidthRequest = IntrinsicRequest::None,
            .intrinsicHeightRequest = IntrinsicRequest::None,
            .position = node->shared.position,
            .specified = {
                .width = tree.animationManager.width(node->animations[animation::Animatable::Width], node->shared.width),
                .height = tree.animationManager.height(node->animations[animation::Animatable::Height], node->shared.height),
            },
            .minimum = {.width = node->shared.minWidth, .height = node->shared.minHeight},
            .maximum = {
                .width = node->shared.maxWidth ? SizeState{*node->shared.maxWidth} : SizeState{std::monostate{}},
                .height = node->shared.maxHeight ? SizeState{*node->shared.maxHeight} : SizeState{std::monostate{}},
            },
            .top = node->shared.top,
            .right = node->shared.right,
            .bottom = node->shared.bottom,
            .left = node->shared.left,
            .paddingTop = node->shared.paddingTop.value_or(node->shared.padding),
            .paddingRight = node->shared.paddingRight.value_or(node->shared.padding),
            .paddingBottom = node->shared.paddingBottom.value_or(node->shared.padding),
            .paddingLeft = node->shared.paddingLeft.value_or(node->shared.padding),
            .borderTop = node->shared.border.topWidth.value_or(node->shared.border.width),
            .borderRight = node->shared.border.rightWidth.value_or(node->shared.border.width),
            .borderBottom = node->shared.border.bottomWidth.value_or(node->shared.border.width),
            .borderLeft = node->shared.border.leftWidth.value_or(node->shared.border.width),
            .margins = margins,
            .aspectRatio = node->shared.aspectRatio,
        };

        SizeResult sizeResult = evaluateSize(tree, node, frameInfo, constraints, sizeRequest, false);

        Constraints childConstraints{};
        childConstraints.availableWidth = sizeResult.innerSize.width;
        childConstraints.availableHeight = sizeResult.innerSize.height;

        for (auto& child : node->children) {
            precomputeMargins(tree, child.get(), frameInfo, childConstraints, collapsedChainMap);
        }
    }

}
