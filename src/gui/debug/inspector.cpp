#include "inspector.hpp"
#include "gui/rendering/renderer.hpp"
#include "instrumentation.hpp"
#include "gui/layout/layout.hpp"
#include "gui/layout/sizing.hpp"
#include <algorithm>
#include <functional>
#include <print>
#include <string>
#include <unordered_map>
#include <vector>
#include "gui/text/fonts.hpp"

namespace Inspector {
    namespace {
        constexpr int KEY_CODE_UP = 126;
        constexpr int KEY_CODE_DOWN = 125;

        std::string zIndexName(std::optional<int64_t> zIndex) {
            if (zIndex.has_value()) {
                return std::to_string(*zIndex);
            }
            return "auto";
        }

        std::string displayName(style::Display display) {
            switch (display) {
                case style::Display::Block: return "Block";
                case style::Display::Inline: return "Inline";
                case style::Display::Flex: return "Flex";
                case style::Display::Grid: return "Grid";
                case style::Display::None: return "None";
            }
        }

        std::string positionName(style::Position position) {
            switch (position) {
                case style::Position::Absolute: return "Absolute";
                case style::Position::Fixed: return "Fixed";
                case style::Position::Static: return "Static";
                case style::Position::Relative: return "Relative";
                case style::Position::Sticky: {
                    return "Sticky";
                }
            }
        }

        std::string overflowName(style::Overflow overflow) {
            switch (overflow) {
                case style::Overflow::Visible: return "Visible";
                case style::Overflow::Hidden: return "Hidden";
                case style::Overflow::Scroll: return "Scroll";
            }
        }

        std::string_view phaseName(instrumentation::Phase phase) {
            using instrumentation::Phase;
            switch (phase) {
                case Phase::Update: return "update";
                case Phase::Fixup: return "fixup";
                case Phase::Atomize: return "atomize";
                case Phase::PreLayout: return "pre-layout";
                case Phase::Layout: return "layout";
                case Phase::PostLayout: return "post-layout";
                case Phase::Place: return "place";
                case Phase::Finalize: return "finalize";
                case Phase::Render: return "render";
                case Phase::GpuWait: return "gpu wait";
                case Phase::DrawableWait: return "drawable";
                case Phase::Count: return "unknown";
            }
        }

        std::string_view recomputeReasonName(instrumentation::RecomputeReason reason) {
            using instrumentation::RecomputeReason;
            switch (reason) {
                case RecomputeReason::None: return "cached";
                case RecomputeReason::Dirty: return "dirty";
                case RecomputeReason::MissingConstraintsKey: return "no key";
                case RecomputeReason::ConstraintsChanged: return "constraints";
                case RecomputeReason::AncestorRecomputed: return "ancestor";
            }
        }

        double milliseconds(std::chrono::nanoseconds duration) {
            return std::chrono::duration<double, std::milli>(duration).count();
        }

        bool hasPropagation(
            instrumentation::DirtyPropagation value,
            instrumentation::DirtyPropagation flag
        ) {
            return (std::to_underlying(value) & std::to_underlying(flag)) != 0;
        }

        bool isAncestorOf(const tree::TreeNode* ancestor, const tree::TreeNode* node) {
            for (auto* current = node; current; current = current->parent) {
                if (current == ancestor) return true;
            }
            return false;
        }

        std::string_view fileName(std::string_view path) {
            auto separator = path.find_last_of("/\\");
            return separator == std::string_view::npos ? path : path.substr(separator + 1);
        }

        Node div() {
            return create(ElementKind::Div);
        }

        Node text(const std::string& content) {
            return create(ElementKind::Text).set(Property::Text, content);
        }

        Node label(const std::string& font, float size, simd_float4 color) {
            return create(ElementKind::Div)
                .set(Property::Display, style::Display::Inline)
                .set(Property::Font, font)
                .set(Property::FontSize, style::Size::pt(size))
                .set(Property::Color, color.x, color.y, color.z, color.w);
        }

        Node overlay(simd_float4 color) {
            return div()
                .set(Property::BackgroundColor, 0.0, 0.0, 0.0, 0.0)
                .set(Property::BorderWidth, style::Size::px(1.0))
                .set(Property::BorderColor, color.x, color.y, color.z, color.w)
                .set(Property::Height, style::Size::px(0))
                .set(Property::Width, style::Size::px(0))
                .set(Property::Position, style::Position::Fixed)
                .set(Property::PointerEvents, style::PointerEvents::None)
                .set(Property::Left, style::Size::px(-10000))
                .set(Property::Top, style::Size::px(-10000));
        }

        Node card(float gap) {
            return div()
                .set(Property::BackgroundColor, 0.075, 0.09, 0.13, 0.9)
                .set(Property::Padding, style::Size::px(10.0))
                .set(Property::CornerRadius, style::Size::px(8.0))
                .set(Property::Display, style::Display::Flex)
                .set(Property::FlexDirection, style::FlexDirection::Col)
                .set(Property::FlexGap, style::Size::px(gap));
        }

        constexpr simd_float4 WHITE{1.0, 1.0, 1.0, 1.0};
        constexpr simd_float4 TITLE{0.55, 0.78, 1.0, 1.0};
        constexpr simd_float4 STATS{0.94, 0.96, 1.0, 1.0};
    }

    Inspector::Inspector():
        mouseXText{text(mouseXLabel())},
        mouseYText{text(mouseYLabel())},
        nodeIDText{text(nodeIdLabel())},
        nodeTypeText{text(nodeTypeLabel())},
        hitStackText{text(hitStackLabel())},
        nodeStyleText{text(nodeStyleLabel())},
        nodePositionText{text(nodePositionLabel())},
        nodeWText{text(nodeWidthLabel())},
        nodeHText{text(nodeHeightLabel())},
        nodeLocalBoxText{text(nodeLocalBoxLabel())},
        nodeScrollText{text(nodeScrollLabel())},
        nodeZIndexText{text(nodeZIndexLabel())},
        nodePathText{text(nodePathLabel())},
        frameStatsText{text("frame: waiting")},
        phaseStatsText{text("phases: waiting")},
        cacheStatsText{text("caches: waiting")},
        renderStatsText{text("render: waiting")},
        hitTestStatsText{text("hit tests: waiting")},
        dirtyPhaseText{text("No selected node")},
        mutationHistoryText{text("No recent mutations")},
        treeViewText{text(treeViewDetails)},
        selectionLabelText{text("None")},
        marginOverlayState{overlay(simd_float4{1.0,0.55,0.15,0.95})},
        paddingOverlayState{overlay(simd_float4{0.3,0.9,0.55,0.95})},
        contentOverlayState{overlay(simd_float4{0.2,0.6,1.0,1.0})},
        selectionLabelState{
            div()
                .set(Property::BackgroundColor, 0.04, 0.08, 0.14, 0.96)
                .set(Property::Padding, style::Size::px(4.0))
                .set(Property::CornerRadius, style::Size::px(4.0))
                .set(Property::Position, style::Position::Fixed)
                .set(Property::PointerEvents, style::PointerEvents::None)
                .set(Property::Left, style::Size::px(-10000))
                .set(Property::Top, style::Size::px(-10000))
            (
                label(Menlo, 10.0, WHITE).set(Property::PointerEvents, style::PointerEvents::None)(selectionLabelText)
            )
        },
        panelHeaderState{
            div()
                .set(Property::Display, style::Display::Flex)
                .set(Property::AlignItems, style::AlignItems::Center)
                .set(Property::JustifyContent, style::JustifyContent::SpaceBetween)
            (
                div()
                    .set(Property::Display, style::Display::Inline)
                    .set(Property::Font, ArialBold)
                    .set(Property::FontSize, style::Size::pt(22.0))
                (
                    text("Inspector")
                ),
                label(Menlo, 12.0, simd_float4{0.65,0.85,1.0,1.0})(frameStatsText)
            )
        },
        panelState{
            div()
                .set(Property::BackgroundColor, 0.035, 0.045, 0.07, 0.8)
                .set(Property::Height, style::Size::px(720))
                .set(Property::Width, style::Size::px(420))
                .set(Property::Position, style::Position::Fixed)
                .set(Property::Padding, style::Size::px(14.0))
                .set(Property::Right, style::Size::px(panelRight))
                .set(Property::Top, style::Size::px(panelTop))
                .set(Property::CornerRadius, style::Size::px(14.0))
                .set(Property::BorderWidth, style::Size::px(1.0))
                .set(Property::BorderColor, 0.22, 0.27, 0.38, 0.9)
                .set(Property::Overflow, style::Overflow::Scroll)
            (
                div()
                    .set(Property::Display, style::Display::Flex)
                    .set(Property::FlexDirection, style::FlexDirection::Col)
                    .set(Property::FlexGap, style::Size::px(12.0))
                (
                    panelHeaderState,
                    card(4.0)
                    (
                        label(ArialBold, 12.0, TITLE)(text("Renderer")),
                        label(Menlo, 11.0, STATS).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(phaseStatsText),
                        label(Menlo, 11.0, STATS).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(cacheStatsText),
                        label(Menlo, 11.0, STATS).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(renderStatsText),
                        label(Menlo, 11.0, STATS)(hitTestStatsText)
                    ),
                    card(3.0)
                    (
                        label(ArialBold, 12.0, TITLE)(text("Selected node")),
                        label(Menlo, 12.0, WHITE)(nodeIDText),
                        label(Menlo, 12.0, WHITE)(nodeTypeText),
                        label(Menlo, 12.0, WHITE)(nodeStyleText),
                        label(Menlo, 12.0, WHITE)(nodePositionText),
                        div()
                            .set(Property::Display, style::Display::Flex)
                            .set(Property::FlexGap, style::Size::px(12.0))
                        (
                            label(Menlo, 12.0, WHITE)(nodeWText),
                            label(Menlo, 12.0, WHITE)(nodeHText)
                        ),
                        label(Menlo, 12.0, WHITE)(nodeLocalBoxText),
                        label(Menlo, 12.0, WHITE)(nodeScrollText),
                        label(Menlo, 12.0, WHITE)(nodeZIndexText),
                        label(Menlo, 12.0, WHITE)(nodePathText)
                    ),
                    card(4.0)
                    (
                        label(ArialBold, 12.0, TITLE)(text("Dirty / recompute")),
                        label(Menlo, 11.0, STATS).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(dirtyPhaseText),
                        label(Menlo, 10.0, simd_float4{0.8,0.84,0.92,1.0}).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(mutationHistoryText)
                    ),
                    card(4.0)
                    (
                        label(ArialBold, 12.0, TITLE)(text("Hit stack  ·  Shift+Up/Down")),
                        label(Menlo, 12.0, WHITE)(hitStackText)
                    ),
                    card(4.0)
                    (
                        label(ArialBold, 12.0, TITLE)(text("Tree")),
                        label(Menlo, 11.0, simd_float4{0.9,0.93,1.0,1.0}).set(Property::WhiteSpace, style::WhiteSpace::PreWrap)(treeViewText)
                    ),
                    div()
                        .set(Property::Display, style::Display::Flex)
                        .set(Property::FlexDirection, style::FlexDirection::Col)
                    (
                        label(ArialBold, 11.0, TITLE)(text("Pointer")),
                        div()
                            .set(Property::Display, style::Display::Flex)
                            .set(Property::FlexGap, style::Size::px(12.0))
                        (
                            label(Menlo, 12.0, WHITE)(mouseXText),
                            label(Menlo, 12.0, WHITE)(mouseYText)
                        )
                    )
                )
            )
        },
        visualizerState{
            div()
                .set(Property::BackgroundColor, 0.0, 0.0, 0.0, 0.0)
                .set(Property::Height, style::Size::px(0))
                .set(Property::Width, style::Size::px(0))
                .set(Property::Position, style::Position::Fixed)
                .set(Property::ZIndex, DEBUG_Z_INDEX)
            (
                marginOverlayState,
                paddingOverlayState,
                contentOverlayState,
                selectionLabelState,
                panelState
            )
        }
    {
        Node{Renderer::active().rootTree.getRoot()->id}(visualizerState);
    }

    void Inspector::observe(const messages::Event& event) {
        lastEventType = event.type;

        if (std::ranges::contains(event.candidates, panelHeaderState.id, &messages::Known::id)) {
            if (event.type == EventType::MouseDown) {
                dragLastPosition = std::get<MousePayload>(event.payload).position;
            } else if (event.type == EventType::MouseDrag) {
                const auto position = std::get<MousePayload>(event.payload).position;
                const auto delta = position - dragLastPosition;
                dragLastPosition = position;

                panelRight -= delta.x;
                panelTop += delta.y;
                panelState
                    .set(Property::Right, style::Size::px(panelRight))
                    .set(Property::Top, style::Size::px(panelTop));
            }
        }

        switch (event.type) {
            case EventType::MouseDown:
            case EventType::MouseUp:
            case EventType::MouseMove:
            case EventType::MouseDrag:
            case EventType::MouseEnter:
            case EventType::MouseLeave:
            case EventType::Click:
                lastMouse = std::get<MousePayload>(event.payload);
                break;
            case EventType::KeyDown:
            case EventType::KeyUp:
                lastKeyboard = std::get<KeyboardPayload>(event.payload);
                break;
            case EventType::ScrollWheel:
                lastScroll = std::get<ScrollPayload>(event.payload);
                break;
            case EventType::Focus:
            case EventType::Blur:
                break;
        }

        auto& tree = Renderer::active().rootTree;
        auto hitNodes = tree.hitTestAll(getMouseState());
        hitNodes.erase(
            std::remove_if(hitNodes.begin(), hitNodes.end(), [this](auto* node) {
                for (auto* current = node; current; current = current->parent) {
                    if (current->id == visualizerState.id) {
                        return true;
                    }
                }

                return false;
            }),
            hitNodes.end()
        );
        hitNodeCount = hitNodes.size();
        tree::TreeNode* selectedNode = nullptr;

        int cycleDirection = 0;
        if (event.type == EventType::KeyDown) {
            const auto& keyboard = std::get<KeyboardPayload>(event.payload);
            if (keyboard.modifiers.shift && keyboard.keyCode == KEY_CODE_UP) {
                cycleDirection = -1;
            }
            if (keyboard.modifiers.shift && keyboard.keyCode == KEY_CODE_DOWN) {
                cycleDirection = 1;
            }
        }

        if (hitNodes.empty()) {
            topNodeID = std::nullopt;
            htNodeID = std::nullopt;
            htNodeElementType = std::nullopt;
            htNodeDisplay = std::nullopt;
            htNodePosition = std::nullopt;
            htNodeOverflow = std::nullopt;
            htNodeX = std::nullopt;
            htNodeY = std::nullopt;
            htNodeW = std::nullopt;
            htNodeH = std::nullopt;
            htNodeLocalX = std::nullopt;
            htNodeLocalY = std::nullopt;
            htNodeLocalW = std::nullopt;
            htNodeLocalH = std::nullopt;
            htNodeScrollX = std::nullopt;
            htNodeScrollY = std::nullopt;
            htNodeZIndex = std::nullopt;
            htNodePath = std::nullopt;
            selectedHitIndex = 0;
        } else {
            auto newTopNodeID = hitNodes[0]->id;
            if (topNodeID != newTopNodeID) {
                topNodeID = newTopNodeID;
                selectedHitIndex = 0;
            }

            if (selectedHitIndex >= hitNodes.size()) {
                selectedHitIndex = 0;
            }

            if (cycleDirection > 0) {
                selectedHitIndex = (selectedHitIndex + 1) % hitNodes.size();
            } else if (cycleDirection < 0) {
                selectedHitIndex = selectedHitIndex == 0 ? hitNodes.size() - 1 : selectedHitIndex - 1;
            }

            auto htNode = hitNodes[selectedHitIndex];
            selectedNode = htNode;
            htNodeID = htNode->id;
            htNodeElementType = std::format("{} ({})", htNode->metadata.displayName, htNode->metadata.backing);
            htNodeDisplay = displayName(htNode->shared.display);
            htNodePosition = positionName(htNode->shared.position);
            htNodeOverflow = overflowName(htNode->shared.overflow);
            std::visit([&](const auto& htNodeLayout) {
                const auto bounds = layout::boundingBox(htNodeLayout.boxFragments);
                htNodeX = bounds.computedBox.x;
                htNodeY = bounds.computedBox.y;
                htNodeW = bounds.computedBox.width;
                htNodeH = bounds.computedBox.height;
                htNodeLocalX = bounds.localComputedBox.x;
                htNodeLocalY = bounds.localComputedBox.y;
                htNodeLocalW = bounds.localComputedBox.width;
                htNodeLocalH = bounds.localComputedBox.height;
            }, htNode->layout->layout);
            htNodeScrollX = float(htNode->scrollOffset.x);
            htNodeScrollY = float(htNode->scrollOffset.y);
            htNodeZIndex = zIndexName(htNode->zIndex);

            std::vector<tree::TreeNode*> path;
            for (auto* node = htNode; node; node = node->parent) {
                path.push_back(node);
            }
            std::reverse(path.begin(), path.end());

            std::string formattedPath;
            for (std::size_t i = 0; i < path.size(); ++i) {
                auto* node = path[i];
                auto line = std::format("{}#{}",
                    node->metadata.displayName,
                    node->id
                );
                formattedPath.append(line.begin(), line.end());
                if (i + 1 < path.size()) {
                    formattedPath.append(" > ");
                }
            }
            htNodePath = formattedPath;
        }

        hitStackDetails.clear();
        if (hitNodes.empty()) {
            hitStackDetails = "None";
        } else {
            for (std::size_t i = 0; i < hitNodes.size(); ++i) {
                auto* node = hitNodes[i];
                hitStackDetails += std::format(
                    "{} {}#{}  z:{}",
                    i == selectedHitIndex ? ">" : " ",
                    node->metadata.displayName,
                    node->id,
                    zIndexName(node->zIndex)
                );
                if (i + 1 < hitNodes.size()) hitStackDetails += '\n';
            }
        }

        std::unordered_map<uint64_t, tree::TreeNode*> nodesById;
        treeViewDetails.clear();
        std::function<void(tree::TreeNode*, std::size_t)> appendTree =
            [&](tree::TreeNode* node, std::size_t depth) {
                if (!node || node->id == visualizerState.id) return;

                nodesById.emplace(node->id, node);
                treeViewDetails.append(depth * 2, ' ');
                treeViewDetails += std::format(
                    "{}{}#{}",
                    htNodeID == node->id ? "> " : "  ",
                    node->metadata.displayName,
                    node->id
                );
                treeViewDetails += '\n';

                for (auto& child : node->children) {
                    appendTree(child.get(), depth + 1);
                }
            };
        appendTree(tree.getRoot(), 0);
        if (!treeViewDetails.empty()) treeViewDetails.pop_back();

        if constexpr (instrumentation::enabled) {
            auto& diagnostics = instrumentation::getDiagnostics();
            const auto& frame = diagnostics.latestFrame();

            frameStatsText.set(Property::Text, std::format(
                "frame {}  {:.2f} ms",
                frame.frameIndex,
                milliseconds(frame.elapsed)
            ));

            std::string phases;
            for (std::size_t i = 0; i < static_cast<std::size_t>(instrumentation::Phase::Count); ++i) {
                auto phase = static_cast<instrumentation::Phase>(i);
                const auto& phaseData = frame.phases[i];
                phases += std::format(
                    "{:<11} {:>6.2f} ms  {:>4} nodes",
                    phaseName(phase),
                    milliseconds(phaseData.elapsed),
                    phaseData.recomputedNodes
                );
                if (i + 1 < static_cast<std::size_t>(instrumentation::Phase::Count)) {
                    phases += '\n';
                }
            }
            phaseStatsText.set(Property::Text, phases);

            cacheStatsText.set(Property::Text, std::format(
                "render order  {} hit / {} miss  {:.2f} ms\n"
                "spec layout   {} hit / {} miss",
                frame.renderOrderCache.hits,
                frame.renderOrderCache.misses,
                milliseconds(frame.renderOrderCache.rebuildTime),
                frame.speculativeLayoutCache.hits,
                frame.speculativeLayoutCache.misses
            ));

            renderStatsText.set(Property::Text, std::format(
                "{} nodes  {} draws  {} atoms\n{} buffer writes  {:.1f} KiB",
                frame.render.nodesEncoded,
                frame.render.drawCalls,
                frame.render.atomsRendered,
                frame.render.bufferWrites,
                static_cast<double>(frame.render.bufferBytes) / 1024.0
            ));

            hitTestStatsText.set(Property::Text, std::format(
                "{} hit tests  {} examined  {} hits  {:.2f} ms",
                frame.hitTests.calls,
                frame.hitTests.nodesExamined,
                frame.hitTests.hits,
                milliseconds(frame.hitTests.elapsed)
            ));

            std::string dirtyDetails;
            if (selectedNode) {
                dirtyDetails = std::format(
                    "dirty self: 0x{:02x}  subtree: 0x{:02x}",
                    std::to_underlying(selectedNode->dirtySelf),
                    std::to_underlying(selectedNode->dirtySubtree)
                );

                if (auto found = diagnostics.nodes().find(selectedNode->id);
                    found != diagnostics.nodes().end()) {
                    constexpr std::array phasesToShow {
                        instrumentation::Phase::Atomize,
                        instrumentation::Phase::Layout,
                        instrumentation::Phase::PostLayout,
                        instrumentation::Phase::Place,
                        instrumentation::Phase::Finalize
                    };
                    for (auto phase : phasesToShow) {
                        auto index = static_cast<std::size_t>(phase);
                        dirtyDetails += std::format(
                            "\n{:<11} {:<11} x{}",
                            phaseName(phase),
                            recomputeReasonName(found->second.lastRecomputeReasons[index]),
                            found->second.recomputeCounts[index]
                        );
                    }
                }
            } else {
                dirtyDetails = "No selected node";
            }
            dirtyPhaseText.set(Property::Text, dirtyDetails);

            std::string mutations;
            std::size_t mutationCount = 0;
            if (selectedNode) {
                for (auto frameIt = diagnostics.frames().rbegin();
                    frameIt != diagnostics.frames().rend() && mutationCount < 6;
                    ++frameIt) {
                    for (auto mutationIt = frameIt->mutations.rbegin();
                        mutationIt != frameIt->mutations.rend() && mutationCount < 6;
                        ++mutationIt) {
                        const auto& mutation = *mutationIt;
                        auto source = nodesById.find(mutation.sourceNodeId);
                        bool affectsSelection = mutation.sourceNodeId == selectedNode->id;
                        if (source != nodesById.end()) {
                            affectsSelection = affectsSelection ||
                                (hasPropagation(
                                    mutation.propagation,
                                    instrumentation::DirtyPropagation::Ancestors
                                ) && isAncestorOf(selectedNode, source->second)) ||
                                (hasPropagation(
                                    mutation.propagation,
                                    instrumentation::DirtyPropagation::Descendants
                                ) && isAncestorOf(source->second, selectedNode));
                        }
                        if (!affectsSelection) continue;

                        if (!mutations.empty()) mutations += '\n';
                        mutations += std::format(
                            "#{}  0x{:02x}→0x{:02x}  {}:{}",
                            mutation.sourceNodeId,
                            mutation.requestedDirtyBits,
                            mutation.effectiveSelfDirtyBits,
                            fileName(mutation.file),
                            mutation.line
                        );
                        mutationCount++;
                    }
                }
            }
            mutationHistoryText.set(
                Property::Text,
                mutations.empty() ? "No recent relevant mutations" : mutations
            );
        }

        updateSelectionOverlay(selectedNode);
    
        nodeIDText.set(Property::Text, nodeIdLabel());
        nodeTypeText.set(Property::Text, nodeTypeLabel());
        hitStackText.set(Property::Text, hitStackLabel());
        nodeStyleText.set(Property::Text, nodeStyleLabel());
        nodePositionText.set(Property::Text, nodePositionLabel());
        nodeWText.set(Property::Text, nodeWidthLabel());
        nodeHText.set(Property::Text, nodeHeightLabel());
        nodeLocalBoxText.set(Property::Text, nodeLocalBoxLabel());
        nodeScrollText.set(Property::Text, nodeScrollLabel());
        nodeZIndexText.set(Property::Text, nodeZIndexLabel());
        nodePathText.set(Property::Text, nodePathLabel());
        treeViewText.set(Property::Text, treeViewDetails);
        mouseXText.set(Property::Text, mouseXLabel());
        mouseYText.set(Property::Text, mouseYLabel());
    }

    void Inspector::updateSelectionOverlay(tree::TreeNode* node) {
        if (!node || !node->layout.has_value()) {
            auto hide = [](auto& overlay) {
                overlay
                    .set(Property::Left, style::Size::px(-10000.0f))
                    .set(Property::Top, style::Size::px(-10000.0f))
                    .set(Property::Width, style::Size::px(0.0f))
                    .set(Property::Height, style::Size::px(0.0f));
            };
            hide(marginOverlayState);
            hide(paddingOverlayState);
            hide(contentOverlayState);
            selectionLabelState
                .set(Property::Left, style::Size::px(-10000.0f))
                .set(Property::Top, style::Size::px(-10000.0f));
            selectionLabelText.set(Property::Text, "None");
            return;
        }

        const auto& result = *node->layout;
        const auto box = std::visit(
            [](const auto& layout) { return layout::boundingBox(layout.boxFragments).computedBox; },
            result.layout
        );
        auto margins = node->preLayout.has_value()
            ? node->preLayout->resolvedMargins
            : ResolvedMargins{};

        marginOverlayState
            .set(Property::Left, style::Size::px(box.x - margins.left))
            .set(Property::Top, style::Size::px(box.y - margins.top))
            .set(Property::Width, style::Size::px(box.width + margins.left + margins.right))
            .set(Property::Height, style::Size::px(box.height + margins.top + margins.bottom));

        paddingOverlayState
            .set(Property::Left, style::Size::px(box.x))
            .set(Property::Top, style::Size::px(box.y))
            .set(Property::Width, style::Size::px(box.width))
            .set(Property::Height, style::Size::px(box.height));

        const auto& padding = result.sizeResult.padding;
        float paddingTop = std::holds_alternative<float>(padding.top) ? std::get<float>(padding.top) : 0.0f;
        float paddingRight = std::holds_alternative<float>(padding.right) ? std::get<float>(padding.right) : 0.0f;
        float paddingBottom = std::holds_alternative<float>(padding.bottom) ? std::get<float>(padding.bottom) : 0.0f;
        float paddingLeft = std::holds_alternative<float>(padding.left) ? std::get<float>(padding.left) : 0.0f;
        contentOverlayState
            .set(Property::Left, style::Size::px(box.x + paddingLeft))
            .set(Property::Top, style::Size::px(box.y + paddingTop))
            .set(Property::Width, style::Size::px(std::max(0.0f, box.width - paddingLeft - paddingRight)))
            .set(Property::Height, style::Size::px(std::max(0.0f, box.height - paddingTop - paddingBottom)));

        selectionLabelText.set(Property::Text, std::format(
            "{}#{}  {:.0f}×{:.0f}",
            node->metadata.displayName,
            node->id,
            box.width,
            box.height
        ));
        selectionLabelState
            .set(Property::Left, style::Size::px(box.x))
            .set(Property::Top, style::Size::px(std::max(0.0f, box.y - 22.0f)));
    }

    // store state
    // add an element with high z index, controlled by cursor, scroll for sorting by z-index or some other control?
    // 

    simd_float2 Inspector::getMouseState() {
        if (lastMouse.has_value()) {
            return simd_float2{lastMouse->position.x, lastMouse->position.y};
        }

        return simd_float2{0.0,0.0};
    }

    std::string Inspector::nodeIdLabel() {
        auto cnid = htNodeID.has_value() ? std::format("currentNodeId: {}", *htNodeID) : std::format("currentNodeId: None");
        return cnid;
    }

    std::string Inspector::nodeTypeLabel() {
        auto type = htNodeElementType.has_value() ? std::format("type: {}", *htNodeElementType) : std::format("type: None");
        return type;
    }

    std::string Inspector::hitStackLabel() {
        return hitStackDetails;
    }

    std::string Inspector::nodeStyleLabel() {
        auto style = htNodeDisplay.has_value() && htNodePosition.has_value() && htNodeOverflow.has_value()
            ? std::format("display: {} posMode: {} overflow: {}", *htNodeDisplay, *htNodePosition, *htNodeOverflow)
            : std::format("style: None");
        return style;
    }

    std::string Inspector::nodePositionLabel() {
        auto position = htNodeX.has_value() && htNodeY.has_value()
            ? std::format("global: {}, {}", *htNodeX, *htNodeY)
            : std::format("global: None");
        return position;
    }

    std::string Inspector::nodeWidthLabel() {
        auto width = htNodeW.has_value() ? std::format("w: {}", *htNodeW) : std::format("w: None");
        return width;
    }

    std::string Inspector::nodeHeightLabel() {
        auto height = htNodeH.has_value() ? std::format("h: {}", *htNodeH) : std::format("h: None");
        return height;
    }

    std::string Inspector::nodeLocalBoxLabel() {
        auto box = htNodeLocalX.has_value() && htNodeLocalY.has_value() && htNodeLocalW.has_value() && htNodeLocalH.has_value()
            ? std::format("local: {}, {} {}x{}", *htNodeLocalX, *htNodeLocalY, *htNodeLocalW, *htNodeLocalH)
            : std::format("local: None");
        return box;
    }

    std::string Inspector::nodeScrollLabel() {
        auto scroll = htNodeScrollX.has_value() && htNodeScrollY.has_value()
            ? std::format("scroll: {}, {}", *htNodeScrollX, *htNodeScrollY)
            : std::format("scroll: None");
        return scroll;
    }

    std::string Inspector::nodeZIndexLabel() {
        auto zIndex = htNodeZIndex.has_value() ? std::format("zIndex: {}", *htNodeZIndex) : std::format("zIndex: None");
        return zIndex;
    }

    std::string Inspector::nodePathLabel() {
        return htNodePath.value_or("path: None");
    }

    std::string Inspector::mouseXLabel() {
        auto [mouseX, mouseY] = getMouseState();
        auto mx = std::format("x: {}", float(mouseX));
        return mx;
    }

    std::string Inspector::mouseYLabel() {
        auto [mouseX, mouseY] = getMouseState();
        auto my = std::format("y: {}", float(mouseY));
        return my;
    }

};
