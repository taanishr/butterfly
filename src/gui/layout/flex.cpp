#include "flex.hpp"
#include "layout.hpp"
#include "sizing.hpp"
#include "common/overloaded.hpp"
#include "gui/tree/render_tree.hpp"
#include <algorithm>
#include <optional>
#include <print>
#include <utility>
#include <variant>

namespace layout {
    Alignment distributeSpace(float remainingSpace, size_t itemCount, DistributeMode mode) {
        Alignment a;
        switch (mode) {
            case DistributeMode::FlexStart: break;
            case DistributeMode::FlexEnd:
                a.initialOffset = remainingSpace; break;
            case DistributeMode::Center:
                a.initialOffset = remainingSpace / 2.0f; break;
            case DistributeMode::SpaceBetween:
                if (remainingSpace <= 0.0f) break;
                if (itemCount > 1) a.spaceBetween = remainingSpace / (itemCount - 1); break;
            case DistributeMode::SpaceAround: {
                if (remainingSpace <= 0.0f) break;
                float gap = remainingSpace / itemCount;
                a.initialOffset = gap / 2.0f;
                a.spaceBetween = gap;
                break;
            }
            case DistributeMode::SpaceEvenly: {
                if (remainingSpace <= 0.0f) break;
                float gap = remainingSpace / (itemCount + 1);
                a.initialOffset = gap;
                a.spaceBetween = gap;
                break;
            }
        }
        return a;
    }

    // why not just make these the same underlying type? feels like mid design
    // i feel like making these constexprs lol
    // and just putting them in a namespace
    DistributeMode toDistributeMode(JustifyContent jc) {
        switch (jc) {
            case JustifyContent::FlexStart:    
                return DistributeMode::FlexStart;
            case JustifyContent::FlexEnd:      
                return DistributeMode::FlexEnd;
            case JustifyContent::Center:       
                return DistributeMode::Center;
            case JustifyContent::SpaceBetween: 
                return DistributeMode::SpaceBetween;
            case JustifyContent::SpaceAround:  
                return DistributeMode::SpaceAround;
            case JustifyContent::SpaceEvenly:  
                return DistributeMode::SpaceEvenly;
        }
    }

    DistributeMode toDistributeMode(AlignContent ac) {
        switch (ac) {
            case AlignContent::Stretch:      
                return DistributeMode::FlexStart;
            case AlignContent::FlexStart:    
                return DistributeMode::FlexStart;
            case AlignContent::FlexEnd:     
                return DistributeMode::FlexEnd;
            case AlignContent::Center:      
                return DistributeMode::Center;
            case AlignContent::SpaceBetween: 
                return DistributeMode::SpaceBetween;
            case AlignContent::SpaceAround:  
                return DistributeMode::SpaceAround;
            case AlignContent::SpaceEvenly:  
                return DistributeMode::SpaceEvenly;
        }
    }

    // do we want this as a method still? feels fairly doa
    auto FlexResolver::prepareChildConstraints() -> Constraints {
        auto newChildConstraints = childConstraints;
        newChildConstraints.inheritedProperties = parentConstraints.inheritedProperties;
        newChildConstraints.parentDisplay = Display::Flex;

        return newChildConstraints;
    }

    auto FlexResolver::phaseB() -> void {
        // FIXME: this is extremely ugly and terribly handled
        resolvedGap = std::visit(Overloaded {
            [&](float availableMain) { return node->shared.flexGap.resolve(Size::px(availableMain)).value_or(0.0f); },
            [&](const auto&) { return node->shared.flexGap.resolve(Size::autoSize()).value_or(0.0f); },
        }, flex.axis.mainSize(availableSize));


        auto preparedChildConstraints = prepareChildConstraints();

        for (uint64_t i = 0; i < node->children.size(); ++i) {
            auto childAsPtr = node->children[i].get();
            auto position = childAsPtr->shared.position;
            if (position == Position::Absolute || position == Position::Fixed) {
                continue;
            }

            if (childAsPtr->getDisplay() == Display::None) {
                continue;
            }

            auto selfAlign = childAsPtr->shared.alignSelf;
            AlignItems effectiveAlign = flex.effectiveAlign(selfAlign);

            SizeRequest childRequest {
                .position = childAsPtr->shared.position,
                .specified = {
                    .width = tree.animationManager.width(childAsPtr->animations[animation::Animatable::Width], childAsPtr->shared.width),
                    .height = tree.animationManager.height(childAsPtr->animations[animation::Animatable::Height], childAsPtr->shared.height),
                },
                .override = {.width = std::monostate{}, .height = std::monostate{}},
                .minimum = {.width = childAsPtr->shared.minWidth, .height = childAsPtr->shared.minHeight},
                .maximum = {
                    .width = childAsPtr->shared.maxWidth ? SizeState{*childAsPtr->shared.maxWidth} : SizeState{std::monostate{}},
                    .height = childAsPtr->shared.maxHeight ? SizeState{*childAsPtr->shared.maxHeight} : SizeState{std::monostate{}},
                },
                .available = availableSize,
                .top = childAsPtr->shared.top,
                .right = childAsPtr->shared.right,
                .bottom = childAsPtr->shared.bottom,
                .left = childAsPtr->shared.left,
                .paddingTop = childAsPtr->shared.paddingTop.value_or(childAsPtr->shared.padding),
                .paddingRight = childAsPtr->shared.paddingRight.value_or(childAsPtr->shared.padding),
                .paddingBottom = childAsPtr->shared.paddingBottom.value_or(childAsPtr->shared.padding),
                .paddingLeft = childAsPtr->shared.paddingLeft.value_or(childAsPtr->shared.padding),
                .borderTop = childAsPtr->shared.border.topWidth.value_or(childAsPtr->shared.border.width),
                .borderRight = childAsPtr->shared.border.rightWidth.value_or(childAsPtr->shared.border.width),
                .borderBottom = childAsPtr->shared.border.bottomWidth.value_or(childAsPtr->shared.border.width),
                .borderLeft = childAsPtr->shared.border.leftWidth.value_or(childAsPtr->shared.border.width),
                .margins = childAsPtr->preLayout->resolvedMargins,
                .aspectRatio = childAsPtr->shared.aspectRatio,
                .automaticWidth = AutomaticSizing::UseContent,
                .automaticHeight = AutomaticSizing::UseContent,
                // why this ternary?
                // https://www.w3.org/TR/css-flexbox-1/#min-size-auto
                /*
                    1) only the main axis is content based
                    2) if overflow: scroll is enabled, the main axis is zero-based (4.5)
                */
                .automaticMinimumWidth = flex.axis.isRow
                                        ? (childAsPtr->shared.overflow == style::Overflow::Scroll
                                            ? AutomaticMinimum::Zero
                                            : AutomaticMinimum::ContentBased
                                          )
                                        : AutomaticMinimum::Zero,
                .automaticMinimumHeight = flex.axis.isRow
                                        ? AutomaticMinimum::Zero
                                        : (childAsPtr->shared.overflow == style::Overflow::Scroll
                                            ? AutomaticMinimum::Zero
                                            : AutomaticMinimum::ContentBased
                                          ),
                .intrinsicWidthRequest = flex.axis.isRow ? IntrinsicRequest::Both : IntrinsicRequest::None,
                .intrinsicHeightRequest = flex.axis.isRow ? IntrinsicRequest::None : IntrinsicRequest::Both,
            };

            /*
                flex 9.8(3)
                If a single-line flex container has a definite cross size, the automatic preferred outer cross size of any stretched flex items 
                is the flex container’s inner cross size (clamped to the flex item’s min and max cross size) and is considered definite.

                That translates to:
                - use the avaiable instead of content sizing an indefinite cross size, bc the available is the flex parent's
                inner size (container inner size)
            */
            bool stretchesToDefiniteCross = effectiveAlign == AlignItems::Stretch && std::holds_alternative<float>(flex.axis.crossSize(availableSize));

            if (stretchesToDefiniteCross) {
                if (flex.axis.isRow) {
                    childRequest.automaticHeight = AutomaticSizing::UseAvailable;
                } else {
                    childRequest.automaticWidth = AutomaticSizing::UseAvailable;
                }
            }

            SizeResult childSizing = evaluateSize(tree, childAsPtr, frameInfo, preparedChildConstraints, childRequest, sizeCache);

            const SizeState& preferredMainSize = flex.axis.mainSize(childSizing.borderBoxSize);
            const auto& measuredMainIntrinsicSizes = flex.axis.isRow ? childSizing.widthIntrinsicSizes : childSizing.heightIntrinsicSizes;
            IntrinsicResult mainIntrinsicSizes {
                .minimum = measuredMainIntrinsicSizes->minimum,
                .maximum = measuredMainIntrinsicSizes->maximum
            };

            const SizeState& flexBaseSize = std::holds_alternative<float>(preferredMainSize) ? preferredMainSize : mainIntrinsicSizes.maximum;
            const SizeState& minimumMainSize = flex.axis.mainSize(childSizing.minimum);
            const SizeState& maximumMainSize = flex.axis.mainSize(childSizing.maximum);

            flex.addItem(
                i,
                childAsPtr,
                flexBaseSize,
                minimumMainSize,
                maximumMainSize,
                mainIntrinsicSizes,
                childAsPtr->preLayout->resolvedMargins,
                effectiveAlign,
                flex.axis.mainSize(availableSize),
                resolvedGap
            );
        }

        if (flex.currentLine.count() > 0) {
            flex.lines.push_back(flex.currentLine);
            flex.currentLine = FlexLine{};
        }

        float totalFlexBaseSize = 0;
        for (auto& line : flex.lines) {
            totalFlexBaseSize += line.totalWithGap(resolvedGap);
        }

        availableMain = std::visit(Overloaded {
            [](float value) { return value; },
            [&](const auto&) { return totalFlexBaseSize; },
        }, flex.axis.mainSize(availableSize));

        resolvedMainSizes = flex.resolveSizes(availableMain, resolvedGap);
    }

    auto FlexResolver::phaseC() -> FlexResolver::FlexResult {
        float minimumCrossContribution = 0.0f;
        float maximumCrossContribution = 0.0f;

        for (auto& line : flex.lines) {
            line.maxCrossSize = 0.0f;
            float lineMinimumCrossContribution = 0.0f;
            float lineMaximumCrossContribution = 0.0f;

            for (auto& item : line.items) {
                auto childNode = node->children[item.childIndex].get();
                auto preparedChildConstraints = prepareChildConstraints();

                SizePair childAvailableSize = availableSize;
                flex.axis.mainSize(childAvailableSize) = item.usedMainSize;
    
                SizeRequest childRequest {
                    .position = childNode->shared.position,
                    .specified = {
                        .width = tree.animationManager.width(childNode->animations[animation::Animatable::Width], childNode->shared.width),
                        .height = tree.animationManager.height(childNode->animations[animation::Animatable::Height], childNode->shared.height),
                    },
                    .override = {.width = std::monostate{}, .height = std::monostate{}},
                    .minimum = {.width = childNode->shared.minWidth, .height = childNode->shared.minHeight},
                    .maximum = {
                        .width = childNode->shared.maxWidth ? SizeState{*childNode->shared.maxWidth} : SizeState{std::monostate{}},
                        .height = childNode->shared.maxHeight ? SizeState{*childNode->shared.maxHeight} : SizeState{std::monostate{}},
                    },
                    .available = childAvailableSize,
                    .top = childNode->shared.top,
                    .right = childNode->shared.right,
                    .bottom = childNode->shared.bottom,
                    .left = childNode->shared.left,
                    .paddingTop = childNode->shared.paddingTop.value_or(childNode->shared.padding),
                    .paddingRight = childNode->shared.paddingRight.value_or(childNode->shared.padding),
                    .paddingBottom = childNode->shared.paddingBottom.value_or(childNode->shared.padding),
                    .paddingLeft = childNode->shared.paddingLeft.value_or(childNode->shared.padding),
                    .borderTop = childNode->shared.border.topWidth.value_or(childNode->shared.border.width),
                    .borderRight = childNode->shared.border.rightWidth.value_or(childNode->shared.border.width),
                    .borderBottom = childNode->shared.border.bottomWidth.value_or(childNode->shared.border.width),
                    .borderLeft = childNode->shared.border.leftWidth.value_or(childNode->shared.border.width),
                    .margins = childNode->preLayout->resolvedMargins,
                    .aspectRatio = childNode->shared.aspectRatio,
                    .automaticWidth = AutomaticSizing::UseContent,
                    .automaticHeight = AutomaticSizing::UseContent,
                    .automaticMinimumWidth = AutomaticMinimum::Zero,
                    .automaticMinimumHeight = AutomaticMinimum::Zero,
                    .intrinsicWidthRequest = flex.axis.isRow ? IntrinsicRequest::None : IntrinsicRequest::Both,
                    .intrinsicHeightRequest = flex.axis.isRow ? IntrinsicRequest::Both : IntrinsicRequest::None,

                };

                flex.axis.mainSize(childRequest.override) = item.usedMainSize;

                if (flex.axis.isRow) {
                    childRequest.automaticHeight = AutomaticSizing::UseContent;
                } else {
                    childRequest.automaticWidth = AutomaticSizing::UseContent;
                }


                SizeResult childSizing = evaluateSize(tree, childNode, frameInfo, preparedChildConstraints, childRequest, sizeCache);

                if (std::holds_alternative<float>(flex.axis.crossSize(childSizing.borderBoxSize))) {
                    item.hypotheticalCrossSize = std::get<float>(flex.axis.crossSize(childSizing.borderBoxSize));
                    lineMaximumCrossContribution = std::max(lineMaximumCrossContribution, item.hypotheticalCrossSize + item.crossMargin);
                    line.maxCrossSize = std::max(line.maxCrossSize, item.hypotheticalCrossSize + item.crossMargin);
                }else {
                    item.hypotheticalCrossSize = 0.0f;
                }

                const auto& measuredCrossIntrinsicSizes = flex.axis.isRow ? childSizing.heightIntrinsicSizes : childSizing.widthIntrinsicSizes;

                // unresolved intrinsic sizes; skip
                if (!std::holds_alternative<float>(measuredCrossIntrinsicSizes->minimum) || !std::holds_alternative<float>(measuredCrossIntrinsicSizes->maximum)) {
                    continue;
                }

                float childMinimumCrossContribution = std::get<float>(measuredCrossIntrinsicSizes->minimum);
                float childMaximumCrossContribution = std::get<float>(measuredCrossIntrinsicSizes->maximum);

                SizeState preferredCross = calculateSize(flex.axis.crossSize(childRequest.specified), flex.axis.crossSize(availableSize));

                if (std::holds_alternative<float>(preferredCross)) {
                    childMinimumCrossContribution = item.hypotheticalCrossSize;
                    childMaximumCrossContribution = item.hypotheticalCrossSize;
                }

                childMinimumCrossContribution += item.crossMargin;
                childMaximumCrossContribution += item.crossMargin;

                lineMinimumCrossContribution = std::max(lineMinimumCrossContribution, childMinimumCrossContribution);
                lineMaximumCrossContribution = std::max(lineMaximumCrossContribution, childMaximumCrossContribution);
                line.maxCrossSize = std::max(line.maxCrossSize, item.hypotheticalCrossSize + item.crossMargin);
            }

            minimumCrossContribution += lineMinimumCrossContribution;
            maximumCrossContribution += lineMaximumCrossContribution;
        }

        float contentCrossSize = 0;

        for (auto& line : flex.lines) 
            contentCrossSize += line.maxCrossSize;
        if (flex.lines.size() > 1) 
            contentCrossSize += resolvedGap * (flex.lines.size() - 1);

        if (flex.lines.size() > 1) {
            float crossGap = resolvedGap * (flex.lines.size() - 1);
            minimumCrossContribution += crossGap;
            maximumCrossContribution += crossGap;
        }

        float availableCross = std::visit(Overloaded {
            [](float value) { return value; },
            [&](const auto&) { return contentCrossSize; },
        }, flex.axis.crossSize(availableSize));

        auto placements = flex.computePlacements(
            resolvedMainSizes,
            availableMain,
            availableCross,
            resolvedGap,
            parentConstraints.inheritedProperties.direction
        );

        for (auto& placement : placements) {
            size_t i = placement.childIndex;
            auto childNode = node->children[i].get();

            auto preparedChildConstraints = prepareChildConstraints();

            auto childPosition = flex.axis.toPhysical(
                placement.mainOffset,
                placement.crossOffset
            );

            const auto& margins = childNode->preLayout->resolvedMargins;
            childPosition.x += margins.left;
            childPosition.y += margins.top;

            preparedChildConstraints.origin = childPosition;
            preparedChildConstraints.cursor = childPosition;
            SizePair childAvailableSize = availableSize;

            flex.axis.mainSize(childAvailableSize) = placement.mainSize;
            flex.axis.crossSize(childAvailableSize) = placement.lineCrossSize;
            SizeRequest childRequest {
                .position = childNode->shared.position,
                .specified = {
                    .width = tree.animationManager.width(childNode->animations[animation::Animatable::Width], childNode->shared.width),
                    .height = tree.animationManager.height(childNode->animations[animation::Animatable::Height], childNode->shared.height),
                },
                .override = {.width = std::monostate{}, .height = std::monostate{}},
                .minimum = {.width = childNode->shared.minWidth, .height = childNode->shared.minHeight},
                .maximum = {
                    .width = childNode->shared.maxWidth ? SizeState{*childNode->shared.maxWidth} : SizeState{std::monostate{}},
                    .height = childNode->shared.maxHeight ? SizeState{*childNode->shared.maxHeight} : SizeState{std::monostate{}},
                },
                .available = childAvailableSize,
                .top = childNode->shared.top,
                .right = childNode->shared.right,
                .bottom = childNode->shared.bottom,
                .left = childNode->shared.left,
                .paddingTop = childNode->shared.paddingTop.value_or(childNode->shared.padding),
                .paddingRight = childNode->shared.paddingRight.value_or(childNode->shared.padding),
                .paddingBottom = childNode->shared.paddingBottom.value_or(childNode->shared.padding),
                .paddingLeft = childNode->shared.paddingLeft.value_or(childNode->shared.padding),
                .borderTop = childNode->shared.border.topWidth.value_or(childNode->shared.border.width),
                .borderRight = childNode->shared.border.rightWidth.value_or(childNode->shared.border.width),
                .borderBottom = childNode->shared.border.bottomWidth.value_or(childNode->shared.border.width),
                .borderLeft = childNode->shared.border.leftWidth.value_or(childNode->shared.border.width),
                .margins = childNode->preLayout->resolvedMargins,
                .aspectRatio = childNode->shared.aspectRatio,
                .automaticWidth = AutomaticSizing::UseContent,
                .automaticHeight = AutomaticSizing::UseContent,
                .automaticMinimumWidth = AutomaticMinimum::Zero,
                .automaticMinimumHeight = AutomaticMinimum::Zero,
            };

            flex.axis.mainSize(childRequest.override) = placement.mainSize;

            if (flex.axis.isRow) {
                childRequest.automaticHeight = placement.alignment == AlignItems::Stretch ? AutomaticSizing::UseAvailable : AutomaticSizing::UseContent;
            } else {
                childRequest.automaticWidth = placement.alignment == AlignItems::Stretch ? AutomaticSizing::UseAvailable : AutomaticSizing::UseContent;
            }

            if (mutate) {
                tree.layoutRecursive(childNode, frameInfo, std::move(preparedChildConstraints), mutate, std::move(childRequest));
            }
        }

        // out of flow items aren't layed out alongside regular flex items
        // instead, they're laid out as if they were the *only flex item*
        // this code redoes the flex pass for them individually.
        for (uint64_t i = 0; i < node->children.size(); ++i) {
            auto childNode = node->children[i].get();
            auto position = childNode->shared.position;
            if (position != Position::Absolute && position != Position::Fixed)
                continue;

            auto preparedChildConstraints = prepareChildConstraints();
            const auto& containingBlock = position == Position::Fixed
                ? preparedChildConstraints.fixedContainingBlock
                : preparedChildConstraints.absoluteContainingBlock;

            SizeRequest childRequest {
                .position = childNode->shared.position,
                .specified = {
                    .width = tree.animationManager.width(childNode->animations[animation::Animatable::Width], childNode->shared.width),
                    .height = tree.animationManager.height(childNode->animations[animation::Animatable::Height], childNode->shared.height),
                },
                .override = {.width = std::monostate{}, .height = std::monostate{}},
                .minimum = {.width = childNode->shared.minWidth, .height = childNode->shared.minHeight},
                .maximum = {
                    .width = childNode->shared.maxWidth ? SizeState{*childNode->shared.maxWidth} : SizeState{std::monostate{}},
                    .height = childNode->shared.maxHeight ? SizeState{*childNode->shared.maxHeight} : SizeState{std::monostate{}},
                },
                .available = {.width = containingBlock.width, .height = containingBlock.height},
                .top = childNode->shared.top,
                .right = childNode->shared.right,
                .bottom = childNode->shared.bottom,
                .left = childNode->shared.left,
                .paddingTop = childNode->shared.paddingTop.value_or(childNode->shared.padding),
                .paddingRight = childNode->shared.paddingRight.value_or(childNode->shared.padding),
                .paddingBottom = childNode->shared.paddingBottom.value_or(childNode->shared.padding),
                .paddingLeft = childNode->shared.paddingLeft.value_or(childNode->shared.padding),
                .borderTop = childNode->shared.border.topWidth.value_or(childNode->shared.border.width),
                .borderRight = childNode->shared.border.rightWidth.value_or(childNode->shared.border.width),
                .borderBottom = childNode->shared.border.bottomWidth.value_or(childNode->shared.border.width),
                .borderLeft = childNode->shared.border.leftWidth.value_or(childNode->shared.border.width),
                .margins = childNode->preLayout->resolvedMargins,
                .aspectRatio = childNode->shared.aspectRatio,
                .automaticWidth = AutomaticSizing::UseContent,
                .automaticHeight = AutomaticSizing::UseContent,
                .automaticMinimumWidth = AutomaticMinimum::Zero,
                .automaticMinimumHeight = AutomaticMinimum::Zero,
            };

            if (mutate) {
                auto direction = parentConstraints.inheritedProperties.direction;
                SizeResult childSizing = evaluateSize(tree, childNode, frameInfo, preparedChildConstraints, childRequest, sizeCache);

                float mainSize = std::holds_alternative<float>(flex.axis.mainSize(childSizing.borderBoxSize))
                    ? std::get<float>(flex.axis.mainSize(childSizing.borderBoxSize))
                    : 0.0f;
                float crossSize = std::holds_alternative<float>(flex.axis.crossSize(childSizing.borderBoxSize))
                    ? std::get<float>(flex.axis.crossSize(childSizing.borderBoxSize))
                    : 0.0f;
                float containerMain = std::holds_alternative<float>(flex.axis.mainSize(availableSize))
                    ? std::get<float>(flex.axis.mainSize(availableSize))
                    : availableMain;

                AlignItems alignment = flex.effectiveAlign(childNode->shared.alignSelf);
                if (alignment == AlignItems::Stretch) {
                    alignment = AlignItems::FlexStart;
                }

                FlexLayout flexContext {node->shared.flexDirection, flex.justifyContent, flex.alignItems, flex.alignContent, flex.flexWrap};
                flexContext.axis.applyDirection(direction);

                flexContext.addItem(
                    i,
                    childNode,
                    mainSize,
                    mainSize,
                    mainSize,
                    {.minimum = mainSize, .maximum = mainSize},
                    childNode->preLayout->resolvedMargins,
                    alignment,
                    containerMain,
                    resolvedGap
                );
                flexContext.currentLine.items.back().hypotheticalCrossSize = crossSize;
                flexContext.lines.push_back(flexContext.currentLine);

                auto resolved = flexContext.resolveSizes(containerMain, resolvedGap);
                auto placements = flexContext.computePlacements(resolved, containerMain, availableCross, resolvedGap, direction);

                for (auto& placement : placements) {
                    preparedChildConstraints.origin = flex.axis.toPhysical(placement.mainOffset, placement.crossOffset);
                    preparedChildConstraints.cursor = preparedChildConstraints.origin;
                }

                tree.layoutRecursive(childNode, frameInfo, std::move(preparedChildConstraints), mutate, std::move(childRequest));
            }
        }

        float minimumMainContribution = 0.0f;
        float maximumMainContribution = 0.0f;

        for (auto& line : flex.lines) {
            minimumMainContribution = std::max(minimumMainContribution, line.totalMinimumContributionWithGap(resolvedGap));
            maximumMainContribution = std::max(maximumMainContribution, line.totalMaximumContributionWithGap(resolvedGap));
        }


        return {
            .mainIntrinsicSizes = {.minimum = minimumMainContribution, .maximum = maximumMainContribution},
            .crossIntrinsicSizes = {.minimum = minimumCrossContribution, .maximum = maximumCrossContribution},
        };
    }

    std::optional<IntrinsicSizes> flexPass(
        RenderTree& tree, TreeNode* node, BlockState& state, const Constraints& constraints, const Constraints& childConstraints,
        const FrameInfo& frameInfo, const SizeResult& sizeResult, const SizeRequest& sizeRequest,
        bool mutate, std::unordered_map<size_t, SizeResult>& sizeCache
    ) {
        auto flexDirection = node->shared.flexDirection;
        auto justifyContent = node->shared.justifyContent;
        auto alignItems = node->shared.alignItems;
        auto alignContentVal = node->shared.alignContent;
        auto flexWrap = node->shared.flexWrap;

        FlexLayout flexContext {flexDirection, justifyContent, alignItems, alignContentVal, flexWrap};
        flexContext.axis.applyDirection(constraints.inheritedProperties.direction);

        // temp variable for padding included available size

        FlexResolver fr {
            tree, node, constraints, childConstraints, flexContext, frameInfo, sizeResult.innerSize,
            mutate, sizeCache
        };

        fr.phaseB();
        auto result = fr.phaseC();

        if (sizeRequest.resolvingIntrinsicWidth) {
            const IntrinsicResult& widthSizes = flexContext.axis.isRow ? result.mainIntrinsicSizes : result.crossIntrinsicSizes;

            IntrinsicSizes content {
                .minimum = std::get<float>(widthSizes.minimum),
                .maximum = std::get<float>(widthSizes.maximum)
            };

            return resolveContributionWidth(content, sizeResult);
        }

        if (sizeRequest.resolvingIntrinsicHeight) {
            const IntrinsicResult& heightSizes = flexContext.axis.isRow ? result.crossIntrinsicSizes : result.mainIntrinsicSizes;

            IntrinsicSizes content {
                .minimum = std::get<float>(heightSizes.minimum),
                .maximum = std::get<float>(heightSizes.maximum)
            };

            IntrinsicSizes contribution = resolveContributionHeight(content, sizeResult);

            if (!state.outOfFlow && !std::holds_alternative<float>(sizeResult.borderBoxSize.height)) {
                state.siblingCursor.y += contribution.maximum;
            }

            return contribution;
        }

        return std::nullopt;
    }

}
