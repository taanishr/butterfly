#include "render_tree.hpp"
#include "gui/context/context_manager.hpp"
#include "gui/server/interpreter.hpp"
#include "gui/layout/layout.hpp"
#include "gui/layout/sizing.hpp"
#include "gui/layout/style.hpp"
#include "common/overloaded.hpp"
#include "tree_node.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <optional>
#include <print>
#include <utility>
#include <variant>

namespace tree {
    using layout::ContainingBlock;
    using layout::LayoutResult;
    using layout::MarginMetadata;
    using layout::IntrinsicSizes;
    using style::ClipUniform;

    void RenderTree::invalidateLayoutCache(TreeNode* node) {
        for (auto* cur = node; cur; cur = cur->parent) {
            layoutCache.erase(cur->id);
        }
    }

    void RenderTree::markDirty(std::source_location source) {
        needsUpdate = true;
        renderOrderDirty = true;
        layoutCache.clear();
        instrumentation::recordRenderOrderInvalidation(
            std::to_underlying(instrumentation::RenderOrderReason::FullTreeDirty)
        );
        if (auto root = getRoot()) {
            instrumentation::recordMutation(
                root->id,
                std::to_underlying(allPhaseDirtyBits()),
                std::to_underlying(allPhaseDirtyBits()),
                root->children.empty()
                    ? instrumentation::DirtyPropagation::None
                    : instrumentation::DirtyPropagation::Descendants,
                source
            );
            markSubtreeDirty(root, allPhaseDirtyBits());
        }
    }

    bool RenderTree::isFrameInfoChanged(const FrameInfo& frameInfo) const {
      return !lastFrameInfo.has_value()
          || lastFrameInfo->width != frameInfo.width
          || lastFrameInfo->height != frameInfo.height
          || lastFrameInfo->scale != frameInfo.scale;
  }

  bool RenderTree::requiresFrame(const FrameInfo& frameInfo) const {
      uint32_t reasons = 0;

      if (needsUpdate) {
          reasons |= std::to_underlying(
              instrumentation::FrameReason::Mutation
          );
      }
      if (isFrameInfoChanged(frameInfo)) {
          reasons |= std::to_underlying(
              instrumentation::FrameReason::FrameInfoChanged
          );
      }

      instrumentation::recordFrameDecision(reasons);
      return reasons != 0;
  }

    void RenderTree::markDirty(TreeNode* node, DirtyBits bits, std::source_location source) {
        if (!node || bits == DirtyBits::None) return;

        needsUpdate = true;

        if (hasDirty(bits, DirtyBits::PaintOrder)) {
            renderOrderDirty = true;
            instrumentation::recordRenderOrderInvalidation(std::to_underlying(
                instrumentation::RenderOrderReason::PaintOrderChanged
            ));
        }

        DirtyBits selfBits = bits;
        if (hasDirty(bits, DirtyBits::Atomize | DirtyBits::Layout | DirtyBits::Fixup)) {
            invalidateLayoutCache(node);
        }

        if (hasDirty(bits, DirtyBits::Atomize | DirtyBits::Layout)) {
            selfBits |= DirtyBits::PostLayout | DirtyBits::Finalize;
        }
        if (hasDirty(bits, DirtyBits::PostLayout)) {
            selfBits |= DirtyBits::Finalize;
        }

        uint8_t propagation = 0;
        if (node->parent) {
            propagation |= std::to_underlying(instrumentation::DirtyPropagation::Ancestors);
        }
        if (!node->children.empty() && hasDirty(bits, DirtyBits::PostLayout)) {
            propagation |= std::to_underlying(instrumentation::DirtyPropagation::Descendants);
        }

        instrumentation::recordMutation(
            node->id,
            std::to_underlying(bits),
            std::to_underlying(selfBits),
            static_cast<instrumentation::DirtyPropagation>(propagation),
            source
        );

        node->dirtySelf |= selfBits;
        node->dirtySubtree |= selfBits;

        for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
            ancestor->dirtySubtree |= selfBits;
        }

        if (hasDirty(bits, DirtyBits::PostLayout)) {
            markSubtreeDirty(node, selfBits & (DirtyBits::PostLayout | DirtyBits::Finalize));
        }

        if (hasDirty(bits, DirtyBits::Atomize | DirtyBits::Layout | DirtyBits::Fixup)) {
            invalidateLayoutCache(node);
        }

        if (hasDirty(bits, DirtyBits::Atomize | DirtyBits::Layout)) {
            DirtyBits ancestorBits = DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
                ancestor->dirtySelf |= ancestorBits;
                ancestor->dirtySubtree |= ancestorBits | selfBits;
            }
        }

        if (hasDirty(bits, DirtyBits::PostLayout)) {
            DirtyBits ancestorBits = DirtyBits::PostLayout | DirtyBits::Finalize;
            for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
                ancestor->dirtySelf |= ancestorBits;
                ancestor->dirtySubtree |= ancestorBits | selfBits;
            }
        }
    }

    void RenderTree::markSubtreeDirty(TreeNode* node, DirtyBits bits) {
        if (!node || bits == DirtyBits::None) return;
        if (hasDirty(bits, DirtyBits::Atomize | DirtyBits::Layout | DirtyBits::Fixup)) {
            layoutCache.erase(node->id);
        }
        node->dirtySelf |= bits;
        node->dirtySubtree |= bits;
        for (auto& child : node->children) {
            markSubtreeDirty(child.get(), bits);
        }
    }

    static DirtyBits animationDirtyBits(size_t animatable) {
        switch (animatable) {
            case animation::Animatable::Width:
            case animation::Animatable::Height:
                return DirtyBits::Atomize | DirtyBits::Layout |
                    DirtyBits::PostLayout | DirtyBits::Finalize;
            case animation::Animatable::Translate:
                return DirtyBits::PostLayout | DirtyBits::Finalize;
            case animation::Animatable::Opacity:
                return DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder;
            case animation::Animatable::BackgroundColor:
            case animation::Animatable::Color:
                return DirtyBits::Finalize;
        }
        return DirtyBits::None;
    }

    void RenderTree::scheduleAnimations(TreeNode* node) {
        if (!node) return;
        for (auto& child : node->children) {
            scheduleAnimations(child.get());
        }

        DirtyBits sticky = DirtyBits::None;
        for (size_t i = 0; i < animation::Animatable::Count; ++i) {
            auto state = node->animations[i];
            if (state) {
                sticky |= animationDirtyBits(i);
                if (i == animation::Animatable::Color) {
                    markSubtreeDirty(node, DirtyBits::Finalize);
                }
                if (!animationManager.nextAnimationStickyState(*state)) {
                    node->animations.reset(i);
                }
            }
        }

        if (sticky != DirtyBits::None) {
            markDirty(node, sticky);
        }
    }

    bool RenderTree::subtreeHasDirty(TreeNode* node, DirtyBits bits) const {
        if (!node) return false;
        return hasDirty(node->dirtySelf | node->dirtySubtree, bits);
    }

    const std::vector<TreeNode*>& RenderTree::sortedRenderOrder() {
        if (!renderOrderDirty && !renderOrderCache.empty()) {
            instrumentation::recordRenderOrderCache(true);
            return renderOrderCache;
        }

        auto rebuildStartedAt = std::chrono::steady_clock::time_point{};
        if constexpr (instrumentation::enabled) {
            rebuildStartedAt = std::chrono::steady_clock::now();
        }
        uint32_t immediateReason = renderOrderCache.empty()
            ? std::to_underlying(instrumentation::RenderOrderReason::EmptyCache)
            : 0;

        uint64_t paintOrderIndex = 0;
        assignPaintOrderIndices(getRoot(), paintOrderIndex);

        renderOrderCache.clear();
        createStackingContexts(getRoot(), renderOrderCache);

        renderOrderDirty = false;
        if constexpr (instrumentation::enabled) {
            instrumentation::recordRenderOrderCache(
                false,
                immediateReason,
                std::chrono::steady_clock::now() - rebuildStartedAt
            );
        }
        return renderOrderCache;
    }

    void resolveInheritedProperties(RenderTree& tree, TreeNode* node)
    {
        const bool hadLayout = node->layout.has_value();
        const auto prev = node->inheritedProperties;

        node->inheritedProperties = node->parent ? node->parent->inheritedProperties : layout::InheritedProperties{};

        if (node->shared.font) {
            node->inheritedProperties.font = gui::ContextManager::getContext().fontMap.id(*node->shared.font);
        }

        if (node->shared.fontSize) {
            node->inheritedProperties.fontSize = *node->shared.fontSize;
        }

        if (node->shared.lineHeight) {
            node->inheritedProperties.lineHeight = *node->shared.lineHeight;
        }

        if (node->shared.whiteSpace) {
            node->inheritedProperties.whiteSpace = *node->shared.whiteSpace;
        }

        if (node->shared.wordBreak) {
            node->inheritedProperties.wordBreak = *node->shared.wordBreak;
        }

        if (node->shared.textAlign) {
            node->inheritedProperties.textAlign = *node->shared.textAlign;
        }

        if (hadLayout && node->inheritedProperties != prev) {
            node->dirtySelf |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            node->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
                ancestor->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            }
            tree.invalidateLayoutCache(node);
        }

        for (auto& child : node->children) {
            resolveInheritedProperties(tree, child.get());
        }
    }

    AppliedWrites RenderTree::applyWrites(UIContext& ctx) {
        if (!writeChannel.ready.load()) {
            return nullptr;
        }

        writeChannel.results = interpret(ctx, *this, writeChannel.writes);
        writeChannel.writes.clear();
        return AppliedWrites{&writeChannel};
    }

    void RenderTree::publishSnapshot() {
        auto snapshot = std::make_shared<Snapshot>();
        snapshot->nodes.reserve(nodesById.size());

        for (const auto& [id, node] : nodesById) {
            layout::LayoutBox box{};

            if (node->layout.has_value()) {
                std::visit([&](const auto& state) {
                    if (state.boxFragments.empty()) {
                        return;
                    }

                    box = state.boxFragments.front().computedBox;
                    for (const auto& fragment : state.boxFragments) {
                        const auto& other = fragment.computedBox;
                        const float right = std::max(box.x + box.width, other.x + other.width);
                        const float bottom = std::max(box.y + box.height, other.y + other.height);
                        box.x = std::min(box.x, other.x);
                        box.y = std::min(box.y, other.y);
                        box.width = right - box.x;
                        box.height = bottom - box.y;
                    }
                }, node->layout->layout);
            }

            snapshot->nodes.emplace(id, NodeSnapshot{
                .shared = node->shared,
                .box = box,
                .transform = node->transform,
                .scrollOffset = node->scrollOffset,
                .zIndex = node->zIndex,
                .animations = node->animations
            });
        }

        snapshotChannel.store(std::move(snapshot));
    }

    // I have a render cache, develop some sort of caching policy that makes these useful
    void RenderTree::update(const FrameInfo& frameInfo, uint64_t frameIndex) {
        for (const auto& pending : pendingDeletes) {
            for (auto* node : collectAllNodes(pending.get())) {
                nodesById.erase(node->id);
                layoutCache.erase(node->id);
            }
        }
        pendingDeletes.clear();

        bool frameInfoChanged = isFrameInfoChanged(frameInfo);
        if (frameInfoChanged) {
            if (auto root = getRoot()) {
                markSubtreeDirty(root, allPhaseDirtyBits());
            }
            renderOrderDirty = true;
            instrumentation::recordRenderOrderInvalidation(
                std::to_underlying(instrumentation::RenderOrderReason::FrameInfoChanged)
            );
        }

        if (!needsUpdate && !frameInfoChanged) {
            return;
        }

        needsUpdate = false;
        lastFrameInfo = frameInfo;

        auto root = getRoot();
        if (!root) return;


        rootConstraints = Constraints {
            .availableWidth = frameInfo.width,
            .availableHeight = frameInfo.height,
            .absoluteContainingBlock = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height,
            },
            .fixedContainingBlock = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height,
            },
        };

        AtomizeConstraints rootAtomizeConstraints{};

        PostLayoutConstraints rootPostLayoutConstraints {
            .containingBlock = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height
            },
            .absoluteContainingBlock = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height,
                .clipCount = 1
            },
            .fixedContainingBlock = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height,
                .clipCount = 1
            },
            .scrollport = {
                .origin = {0, 0},
                .width = frameInfo.width,
                .height = frameInfo.height
            },
            .clipUniforms = {
                ClipUniform {
                    .rectCenter = {frameInfo.width * 0.5f, frameInfo.height * 0.5f},
                    .halfExtent = {frameInfo.width * 0.5f, frameInfo.height * 0.5f},
                    .cornerRadius = {}
                }
            },
        };

        if (subtreeHasDirty(root, DirtyBits::Atomize | DirtyBits::Layout) || !root->atomized.has_value()) {
            instrumentation::PhaseTimer timer{instrumentation::Phase::Fixup};
            fixupPhase(root);
        }

        if (subtreeHasDirty(root, DirtyBits::Atomize) || !root->atomized.has_value()) {
            instrumentation::PhaseTimer timer{instrumentation::Phase::Atomize};
            if (!atomizePhase(root, rootAtomizeConstraints)) {
                return;
            }
        }
    
        // Layout pass
        // precompute margin metadata + intents
        bool needsLayoutPass = subtreeHasDirty(root, DirtyBits::Layout) || !root->layout.has_value();
        if (needsLayoutPass && (subtreeHasDirty(root, DirtyBits::Layout) || !root->preLayout.has_value())) {
            instrumentation::PhaseTimer timer{instrumentation::Phase::PreLayout};
            preLayoutPhase(root, frameInfo, rootConstraints);
        }
        // initial layout pass
        if (needsLayoutPass) {
            sizeCache.clear();
            frameLayoutCacheHits = 0;
            frameLayoutCacheMisses = 0;
            instrumentation::PhaseTimer timer{instrumentation::Phase::Layout};
            layoutPhase(root, frameInfo, rootConstraints);
        }

        sortedRenderOrder();
        // postLayout: resolve global positions (serial, top-down) + reconcile atoms
        if (subtreeHasDirty(root, DirtyBits::PostLayout) || !root->layout.has_value()) {
            instrumentation::PhaseTimer timer{instrumentation::Phase::PostLayout};
            postLayoutPhase(root, frameInfo, rootPostLayoutConstraints);
        }

        static const bool verifyLayoutCache = [] {
            const char* env = std::getenv("BUTTERFLY_VERIFY_LAYOUT_CACHE");
            return env && env[0] == '1';
        }();
        if (verifyLayoutCache && needsLayoutPass) {
            std::unordered_map<uint64_t, std::vector<layout::LayoutBox>> cachedBoxes;
            auto snapshotBoxes = [&](auto& self, TreeNode* n) -> void {
                if (!n || n->getDisplay() == Display::None) return;
                if (n->layout.has_value()) {
                    std::visit([&](const auto& state) {
                        auto& boxes = cachedBoxes[n->id];
                        boxes.reserve(state.boxFragments.size());
                        for (const auto& f : state.boxFragments) {
                            boxes.push_back(f.computedBox);
                        }
                    }, n->layout->layout);
                }
                for (auto& child : n->children) self(self, child.get());
            };
            snapshotBoxes(snapshotBoxes, root);

            bypassLayoutCache = true;
            sizeCache.clear();
            layoutPhase(root, frameInfo, rootConstraints);
            PostLayoutConstraints verifyPostConstraints = rootPostLayoutConstraints;
            postLayoutPhase(root, frameInfo, verifyPostConstraints, true);
            bypassLayoutCache = false;

            auto compareBoxes = [&](auto& self, TreeNode* n) -> void {
                if (!n || n->getDisplay() == Display::None) return;
                if (n->layout.has_value()) {
                    std::visit([&](const auto& state) {
                        const auto it = cachedBoxes.find(n->id);
                        bool match = it != cachedBoxes.end() && it->second.size() == state.boxFragments.size();
                        if (match) {
                            for (size_t i = 0; i < state.boxFragments.size(); ++i) {
                                const auto& a = it->second[i];
                                const auto& b = state.boxFragments[i].computedBox;
                                if (a.x != b.x || a.y != b.y || a.width != b.width || a.height != b.height) {
                                    match = false;
                                    std::println(
                                        "[verifyLayoutCache] mismatch node {} ({}) frag {}: cached=({},{},{},{}) vs uncached=({},{},{},{})",
                                        n->id, n->metadata.displayName, i,
                                        a.x, a.y, a.width, a.height,
                                        b.x, b.y, b.width, b.height
                                    );
                                    break;
                                }
                            }
                        } else {
                            std::println(
                                "[verifyLayoutCache] fragment count mismatch node {} ({})",
                                n->id, n->metadata.displayName
                            );
                        }
                        assert(match && "Temporal layout cache mismatch against forced uncached layout!");
                    }, n->layout->layout);
                }
                for (auto& child : n->children) self(self, child.get());
            };
            compareBoxes(compareBoxes, root);
            std::println(
                "[verifyLayoutCache] frame {} OK (hits={}, misses={}, cached_nodes={})",
                frameIndex,
                frameLayoutCacheHits,
                frameLayoutCacheMisses,
                layoutCache.size()
            );
        }

        if (subtreeHasDirty(root, DirtyBits::Finalize) || !root->finalized.has_value()) {
            instrumentation::PhaseTimer timer{instrumentation::Phase::Finalize};
            finalizePhase(root, rootPostLayoutConstraints);
        }

        scheduleAnimations(root);

        publishSnapshot();
    }

    void RenderTree::render(MTL::RenderCommandEncoder* encoder) {
        auto& allNodes = sortedRenderOrder();
        uint64_t atomCount = 0;
        
        // serially encoded; encoders are not thread safe
        for (auto node : allNodes) {
            if (node->atomized.has_value()) {
                const auto& atomized = *node->atomized;
                atomCount += atomized.usesDrawableAtoms ? atomized.drawableAtoms.size() : atomized.atoms.size();
            }
            auto& finalized = node->finalized;
            node->element->encode(encoder, finalized);
        }
        instrumentation::recordRenderWork(allNodes.size(), allNodes.size(), atomCount);
    }

    // consider safer way of accessing cache?
    std::expected<void, bidi::BidiError> RenderTree::atomizePhase(
        TreeNode* node,
        AtomizeConstraints& constraints
    ) {
        if (node->getDisplay() == Display::None) {
            return {};
        }

        // if the bidi input changes (correctly computed),
        // then we need to redo atomization
        if (node->textBidiInput != constraints.textBidiInput) {
            node->dirtySelf |= DirtyBits::Atomize;
        }

        node->textBidiInput = constraints.textBidiInput;
        constraints.inheritedProperties.font = node->inheritedProperties.font;
        constraints.inheritedProperties.fontSize = node->inheritedProperties.fontSize;
        constraints.inheritedProperties.lineHeight = node->inheritedProperties.lineHeight;
        constraints.inheritedProperties.whiteSpace = node->inheritedProperties.whiteSpace;
        constraints.inheritedProperties.wordBreak = node->inheritedProperties.wordBreak;
        constraints.inheritedProperties.textAlign = node->inheritedProperties.textAlign;

        if (hasDirty(node->dirtySelf, DirtyBits::Atomize)) {
            instrumentation::recordRecompute(node->id, instrumentation::Phase::Atomize, instrumentation::RecomputeReason::Dirty);
            auto& shared = node->shared;
            auto atomized = node->element->atomize(constraints, shared);
            node->atomized = atomized;
            node->dirtySelf |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            node->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            for (auto* ancestor = node->parent; ancestor; ancestor = ancestor->parent) {
                ancestor->dirtySubtree |= DirtyBits::Layout | DirtyBits::PostLayout | DirtyBits::Finalize;
            }
            invalidateLayoutCache(node);
        }

        AtomizeConstraints childConstraints = constraints;
        auto childBidiInputs = prepareChildBidiInputs(
            node,
            childConstraints.inheritedProperties.direction
        );
        if (!childBidiInputs) return std::unexpected{childBidiInputs.error()};
        for (size_t i = 0; i < node->children.size(); ++i) {
            childConstraints.textBidiInput = std::move((*childBidiInputs)[i]);
            auto result = atomizePhase(node->children[i].get(), childConstraints);
            if (!result) return result;
        }

        clearDirty(node, DirtyBits::Atomize);
        return {};
    }

    void blockifyChildren(TreeNode* node) {
        bool blockifyingParent = node->getDisplay() == Display::Flex || node->getDisplay() == Display::Grid;

        for (auto& child : node->children) {
            auto display = child->shared.display;
            bool childOutOfFlow = child->shared.position == Position::Absolute || child->shared.position == Position::Fixed;
            if ((blockifyingParent || childOutOfFlow) && !child->shared.text && display == Display::Inline) {
                display = Display::Block;
            }

            if (child->getDisplay() != display) {
                child->dirtySelf |= DirtyBits::Fixup;
                child->dirtySubtree |= DirtyBits::Fixup;
            }
            child->computedDisplay = display;
        }
    }

    std::unique_ptr<TreeNode> makeAnonymousBox() {
        auto& ctx = gui::ContextManager::getContext();
        auto& proc = gui::getDivProcessor(ctx);

        auto box = std::make_unique<TreeNode>(elements::Div{ctx}, proc);
        box->metadata.anonymous = true;
        box->metadata.displayName = "anonymous";
        box->shared.display = Display::Block;
        return box;
    }

    constexpr DirtyBits structureDirtyBits() {
        return DirtyBits::Atomize | DirtyBits::Layout |
            DirtyBits::PostLayout | DirtyBits::Finalize | DirtyBits::PaintOrder;
    }

    void markPendingDelete(TreeNode* node) {
        node->pendingDelete = true;
        for (auto& child : node->children) {
            markPendingDelete(child.get());
        }
    }

    void RenderTree::removeNode(TreeNode* node, std::source_location source) {
        if (!node || !node->parent || node->pendingDelete) {
            return;
        }

        auto* oldImmediateParent = node->parent;
        auto* oldLogicalParent = oldImmediateParent->metadata.anonymous ? oldImmediateParent->parent : oldImmediateParent;
        auto& siblings = oldImmediateParent->children;
        auto it = std::find_if(siblings.begin(), siblings.end(), [&](auto& child) {
            return child.get() == node;
        });
        if (it == siblings.end()) {
            return;
        }

        pendingDeletes.push_back(std::move(*it));
        siblings.erase(it);

        node->parent = nullptr;
        markPendingDelete(node);
        markDirty(oldLogicalParent, structureDirtyBits() | DirtyBits::Fixup, source);
    }

    void moveIntoBox(RenderTree& tree, TreeNode* box, std::unique_ptr<TreeNode>&& child) {
        child->parent = box;
        auto* moved = child.get();
        box->children.push_back(std::move(child));
        tree.markDirty(moved, structureDirtyBits());
    }

    void wrapTextRuns(RenderTree& tree, TreeNode* parent) {
        TreeNode* current = nullptr;

        for (auto& child : parent->children) {
            bool childOutOfFlow = child->shared.position == Position::Absolute || child->shared.position == Position::Fixed;
            if (child->getDisplay() == Display::None || (parent->getDisplay() == Display::Block && childOutOfFlow)) {
                if (current) {
                    moveIntoBox(tree, current, std::move(child));
                }
                continue;
            }

            if (child->getDisplay() == Display::Inline) {
                if (!current) {
                    auto box = makeAnonymousBox();
                    box->parent = parent;
                    current = box.get();
                    tree.nodesById[box->id] = current;
                    std::swap(child, box);
                    moveIntoBox(tree, current, std::move(box));
                } else {
                    moveIntoBox(tree, current, std::move(child));
                }
            } else {
                current = nullptr;
            }
        }

        std::erase_if(parent->children, [](auto& child) {
            return !child;
        });

        for (auto& child : parent->children) {
            if (!child->metadata.anonymous) {
                continue;
            }

            bool whitespaceOnly = std::ranges::all_of(child->children, [](auto& runChild) {
                if (runChild->getDisplay() == Display::None) {
                    return true;
                }

                const auto& text = runChild->shared.text;
                return text && std::ranges::all_of(*text, [](char c) {
                    return elements::isTextWhitespace(c);
                });
            });

            if (whitespaceOnly) {
                child->computedDisplay = Display::None;
            }
        }
    }

    void dissolveAnonymousBoxes(RenderTree& tree, TreeNode* parent) {
        bool hasAnonymous = std::any_of(parent->children.begin(), parent->children.end(), [](auto& child) {
            return child->metadata.anonymous;
        });

        if (!hasAnonymous) {
            return;
        }

        std::vector<std::unique_ptr<TreeNode>> children;
        children.reserve(parent->children.size());

        for (auto& child : parent->children) {
            if (!child->metadata.anonymous) {
                children.push_back(std::move(child));
                continue;
            }

            for (auto& grandchild : child->children) {
                grandchild->parent = parent;
                children.push_back(std::move(grandchild));
            }
            tree.nodesById.erase(child->id);
        }

        parent->children = std::move(children);
        for (auto& child : parent->children) {
            tree.markDirty(child.get(), structureDirtyBits());
        }
    }

    bool hasMixedContent(TreeNode* node) {
        bool hasInline = false;
        bool hasBlock = false;

        for (auto& child : node->children) {
            bool childOutOfFlow = child->shared.position == Position::Absolute || child->shared.position == Position::Fixed;
            if (child->getDisplay() == Display::None || childOutOfFlow) {
                continue;
            }

            if (child->getDisplay() == Display::Inline) {
                hasInline = true;
            } else {
                hasBlock = true;
            }

            if (hasInline && hasBlock) {
                return true;
            }
        }

        return false;
    }

    void resolveBoxStructure(RenderTree& tree, TreeNode* node) {
        if (!hasDirty(node->dirtySubtree, DirtyBits::Fixup)) {
            return;
        }

        if (hasDirty(node->dirtySelf, DirtyBits::Fixup)) {
            dissolveAnonymousBoxes(tree, node);
            blockifyChildren(node);

            auto display = node->getDisplay();
            if (display == Display::Flex || display == Display::Grid || (display == Display::Block && hasMixedContent(node))) {
                wrapTextRuns(tree, node);
            }
        }

        for (auto& child : node->children) {
            resolveBoxStructure(tree, child.get());
        }

        clearDirty(node, DirtyBits::Fixup);
    }

    void RenderTree::fixupPhase(TreeNode* node) {
        resolveBoxStructure(*this, node);
        resolveInheritedProperties(*this, node);
    }

    void buildCollapsedChains(
        TreeNode* node,
        std::unordered_map<ChainID, CollapsedChain>& chainMap,
        ChainID& nextChainId,
        CollapsedChain* collapsedTopChain,
        CollapsedChain* collapsedBottomChain
    )
    {
        // find first/last collapsable child
        TreeNode* firstInFlowCollapsableChild = nullptr;
        TreeNode* lastInFlowCollapsableChild = nullptr;

        for (auto& child : node->children) {
            auto position = child->shared.position;
            auto display = child->getDisplay();

            if ((position == Position::Static || position == Position::Relative) && display == Display::Block) {
                if (firstInFlowCollapsableChild == nullptr) firstInFlowCollapsableChild = child.get();
                lastInFlowCollapsableChild = child.get();
            }
        }

        // check if out of flow
        auto currPosition = node->shared.position;
        bool currOutOfFlow = currPosition == Position::Absolute || currPosition == Position::Fixed;

        // this eliminates flex/grid... is that what we want?
        if (currOutOfFlow || node->getDisplay() != Display::Block) {
            firstInFlowCollapsableChild = nullptr;
            lastInFlowCollapsableChild = nullptr;
        }

        // skip continuation if padding defined
        bool nodeBlocksTopChain = node->shared.paddingTop.has_value();
        bool nodeBlocksBottomChain = node->shared.paddingBottom.has_value();

        if (nodeBlocksTopChain) {
            firstInFlowCollapsableChild = nullptr;
        }

        if (nodeBlocksBottomChain) {
            lastInFlowCollapsableChild = nullptr;
        }

        Size marginTop = node->getMarginTop();
        Size marginBottom = node->getMarginBottom();

        // check if has top chains; if not, create new ones (which will be propagated to first and last child)
        CollapsedChain newCollapsedTopChain;
        CollapsedChain newCollapsedBottomChain;
        CollapsedChain* propagatedTopChain = collapsedTopChain;
        CollapsedChain* propagatedBottomChain = collapsedBottomChain;

        if (!collapsedTopChain) {
            newCollapsedTopChain = {
                .id = nextChainId++,
                .root = node,
                .intent = marginTop,
                .depth = 1
            };

            propagatedTopChain = &newCollapsedTopChain;
        }else {
            if (marginTop.value > collapsedTopChain->intent.value) {
                collapsedTopChain->intent = marginTop;
            }
            
            collapsedTopChain->depth++;

            if (!firstInFlowCollapsableChild) {
                chainMap[collapsedTopChain->id] = *collapsedTopChain;
            }
        }

        if (!collapsedBottomChain) {
            newCollapsedBottomChain = {
                .id = nextChainId++,
                .root = node,
                .intent = marginBottom,
                .depth = 1
            };

            propagatedBottomChain = &newCollapsedBottomChain;
        }else {
            if (marginBottom.value > collapsedBottomChain->intent.value) {
                collapsedBottomChain->intent = marginBottom;
            }

            collapsedBottomChain->depth++;

            if (!lastInFlowCollapsableChild) {
                chainMap[collapsedBottomChain->id] = *collapsedBottomChain;
            }
        }

        for (auto& child : node->children) {
            auto rawChild = child.get();

            if (rawChild == firstInFlowCollapsableChild) {
                buildCollapsedChains(rawChild, chainMap, nextChainId, propagatedTopChain, nullptr);
            }else if (rawChild == lastInFlowCollapsableChild) {
                buildCollapsedChains(rawChild, chainMap, nextChainId, nullptr, propagatedBottomChain);
            }else {
                buildCollapsedChains(rawChild, chainMap, nextChainId, nullptr, nullptr);
            }
        }

        MarginMetadata marginMetadata {
            .topChainId = propagatedTopChain->id,
            .bottomChainId = propagatedBottomChain->id
        };

        if (!node->preLayout.has_value()) {
            node->preLayout = PreLayoutResult{};
        }

        node->preLayout->marginMetadata = marginMetadata;
    }


    void RenderTree::preLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints) {
        collapsedChainMap.clear();
        nextChainId = 0;

        buildCollapsedChains(node, collapsedChainMap, nextChainId, nullptr, nullptr);

        precomputeMargins(*this, node, frameInfo, constraints, collapsedChainMap);
    }

    // this should exist for entry pt reasons; makes sense
    void RenderTree::layoutPhase(
        TreeNode* node,
        const FrameInfo& frameInfo,
        Constraints constraints
    ) {
        auto rootResult = layoutRecursive(node, frameInfo, constraints, true);
        if (node->getDisplay() != Display::None && node->preLayout.has_value()) {
            const layout::FlowCursor rootFlow{};
            const auto rootInput = layout::toLayoutInput(node->shared, node->getDisplay());
            const simd_float2 rootOffset = layout::resolvePosition(layout::PositionResolutionContext {
                .flow = rootFlow,
                .constraints = constraints,
                .layoutInput = rootInput,
                .sizeResult = rootResult.sizeResult,
                .margins = node->preLayout->resolvedMargins,
            });
            setNodeLocalOffset(node, rootOffset);
        }
    }

    LayoutResult RenderTree::layoutRecursive(
        TreeNode* node,
        const FrameInfo& frameInfo,
        Constraints constraints,
        bool mutate,
        std::optional<SizeRequest> sizeRequestOverride, // not a fan of these two sources of truth existing
        std::optional<IntrinsicRequest> intrinsicWidthRequestOverride,
        std::optional<IntrinsicRequest> intrinsicHeightRequestOverride,
        const layout::FlowCursor* flow,
        const layout::InlineFormattingInput* inlineFormatting
    ) {
        constraints.inheritedProperties.font = node->inheritedProperties.font;
        constraints.inheritedProperties.fontSize = node->inheritedProperties.fontSize;
        constraints.inheritedProperties.lineHeight = node->inheritedProperties.lineHeight;
        constraints.inheritedProperties.whiteSpace = node->inheritedProperties.whiteSpace;
        constraints.inheritedProperties.wordBreak = node->inheritedProperties.wordBreak;
        constraints.inheritedProperties.textAlign = node->inheritedProperties.textAlign;

        const bool cacheable = mutate
            && !bypassLayoutCache
            && node->getDisplay() != Display::Inline
            && node->getDisplay() != Display::None;

        std::optional<LayoutCacheEntry> incomingEntry;
        if (cacheable) {
            incomingEntry.emplace(LayoutCacheEntry {
                .constraints = constraints,
                .sizeRequestOverride = sizeRequestOverride,
                .intrinsicWidthRequestOverride = intrinsicWidthRequestOverride,
                .intrinsicHeightRequestOverride = intrinsicHeightRequestOverride,
            });

            if (!hasDirty(node->dirtySelf | node->dirtySubtree, DirtyBits::Layout) && node->layout.has_value()) {
                auto it = layoutCache.find(node->id);
                if (it != layoutCache.end() && it->second == *incomingEntry) {
                    ++frameLayoutCacheHits;
                    return *node->layout;
                }
            }
            ++frameLayoutCacheMisses;
        } else if (mutate && node->getDisplay() == Display::None) {
            layoutCache.erase(node->id);
        }

        if (mutate) {
            instrumentation::recordRecompute(
                node->id,
                instrumentation::Phase::Layout,
                hasDirty(node->dirtySelf, DirtyBits::Layout)
                    ? instrumentation::RecomputeReason::Dirty
                    : instrumentation::RecomputeReason::AncestorRecomputed
            );
        }

        auto& atomized = *node->atomized;
        auto& prelayout = *node->preLayout;

        SizePair available {.width = constraints.availableWidth, .height = constraints.availableHeight};

        if (node->shared.position == Position::Absolute) {
            available = {.width = constraints.absoluteContainingBlock.width, .height = constraints.absoluteContainingBlock.height};
        } else if (node->shared.position == Position::Fixed) {
            available = {.width = constraints.fixedContainingBlock.width, .height = constraints.fixedContainingBlock.height};
        }

        SizeRequest sizeRequest = sizeRequestOverride
            ? std::move(*sizeRequestOverride)
            : SizeRequest {
                .position = node->shared.position,
                .specified = {
                    .width = animationManager.width(node->animations[animation::Animatable::Width], node->shared.width),
                    .height = animationManager.height(node->animations[animation::Animatable::Height], node->shared.height),
                },
                .minimum = {.width = node->shared.minWidth, .height = node->shared.minHeight},
                .maximum = {
                    .width = node->shared.maxWidth ? SizeState{*node->shared.maxWidth} : SizeState{std::monostate{}},
                    .height = node->shared.maxHeight ? SizeState{*node->shared.maxHeight} : SizeState{std::monostate{}},
                },
                .available = available,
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
                .margins = prelayout.resolvedMargins,
                .aspectRatio = node->shared.aspectRatio,
                .automaticWidth = (node->shared.position == Position::Absolute || node->shared.position == Position::Fixed) ? AutomaticSizing::UseContent : AutomaticSizing::UseAvailable,
                .automaticHeight = AutomaticSizing::UseContent,
                .automaticMinimumWidth = AutomaticMinimum::Zero,
                .automaticMinimumHeight = AutomaticMinimum::Zero,
            };

        if (intrinsicWidthRequestOverride.value_or(IntrinsicRequest::None) != IntrinsicRequest::None) {
            sizeRequest.intrinsicWidthRequest = intrinsicWidthRequestOverride;
            sizeRequest.resolvingIntrinsicWidth = true;
        }

        if (intrinsicHeightRequestOverride.value_or(IntrinsicRequest::None) != IntrinsicRequest::None) {
            sizeRequest.intrinsicHeightRequest = intrinsicHeightRequestOverride;
            sizeRequest.resolvingIntrinsicHeight = true;
        }

        auto sizeResult = evaluateSize(*this, node, frameInfo, constraints, sizeRequest, sizeCache);

        // what i should do now:
        // make this take in a size result instead of doing the computation separately
        auto [layout, childConstraints] = node->element->layout(
            constraints,
            flow,
            inlineFormatting,
            node->getDisplay(),
            prelayout.resolvedMargins,
            node->shared,
            atomized,
            sizeResult
        );

        childConstraints.inheritedProperties = constraints.inheritedProperties;

        // here: absolute replaces its containing block if
        // not static or is transformed
        if (node->shared.position != Position::Static || node->shared.transform) {
            childConstraints.absoluteContainingBlock = {
                .origin = {0.0f, 0.0f},
                .width = sizeResult.paddingBoxSize.width,
                .height = sizeResult.paddingBoxSize.height,
            };
        } else {
            childConstraints.absoluteContainingBlock = constraints.absoluteContainingBlock;
        }

        // here; fixed replaces its containing block if transformed
        if (node->shared.transform) {
            childConstraints.fixedContainingBlock = childConstraints.absoluteContainingBlock;
        } else {
            childConstraints.fixedContainingBlock = constraints.fixedContainingBlock;
        }

        std::optional<IntrinsicSizes> intrinsicResult;
        
        auto display = node->getDisplay();

        switch (display) {
            case style::Display::Flex: {
                intrinsicResult = layout::flexPass(*this, node, std::get<layout::BlockState>(layout), constraints, childConstraints, frameInfo, sizeResult, sizeRequest, mutate, sizeCache);
                break;
            }
            case style::Display::Grid: {
                intrinsicResult = layout::gridPass(*this, node, std::get<layout::BlockState>(layout), constraints, childConstraints, frameInfo, sizeResult, sizeRequest, mutate, sizeCache);
                break;
            }
            case style::Display::Block: {
                intrinsicResult = layout::blockPass(*this, node, frameInfo, std::get<layout::BlockState>(layout), childConstraints, sizeRequest, sizeResult, mutate, sizeCache);
                break;
            }
            case style::Display::Inline: {
                intrinsicResult = layout::inlinePass(*this, node, frameInfo, std::get<layout::InlineState>(layout), childConstraints, sizeRequest, mutate, sizeCache);
                break;
            }
            case style::Display::None: {
                break;
            }
        }

        std::visit([&](auto& state) {
            for (auto& fragment : state.boxFragments) {
                fragment.localComputedBox = fragment.computedBox;
                fragment.localComputedPaddingBox = fragment.computedPaddingBox;
                fragment.localComputedInnerBox = fragment.computedInnerBox;
            }
            state.localAtomOffsets = state.atomOffsets;
        }, layout);

        LayoutResult output {
            .layout = std::move(layout),
            .sizeResult = sizeResult,
            .intrinsicSizes = intrinsicResult
        };

        if (mutate) {
            // Preserve previous frame's global computed boxes so postLayoutPhase can detect
            // whether this node's global geometry actually changed before cascading to cached children.
            if (node->layout.has_value() && node->layout->layout.index() == output.layout.index()) {
                std::visit([&](const auto& prevState) {
                    using StateT = std::decay_t<decltype(prevState)>;
                    auto& nextState = std::get<StateT>(output.layout);
                    if (prevState.boxFragments.size() == nextState.boxFragments.size()) {
                        for (size_t i = 0; i < prevState.boxFragments.size(); ++i) {
                            nextState.boxFragments[i].computedBox = prevState.boxFragments[i].computedBox;
                            nextState.boxFragments[i].computedPaddingBox = prevState.boxFragments[i].computedPaddingBox;
                            nextState.boxFragments[i].computedInnerBox = prevState.boxFragments[i].computedInnerBox;
                        }
                    }
                    nextState.clipUniforms = prevState.clipUniforms;
                }, node->layout->layout);
            }

            node->layout = output;
            clearDirty(node, DirtyBits::Layout);
            node->dirtySelf |= DirtyBits::PostLayout | DirtyBits::Finalize;

            if (cacheable && incomingEntry.has_value()) {
                layoutCache[node->id] = std::move(*incomingEntry);
            }
        }

        return output;
    }

    static bool layoutBoxEqual(const layout::LayoutBox& a, const layout::LayoutBox& b) {
        return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
    }

    static bool matrixEqual(const simd_float3x3& a, const simd_float3x3& b) {
        return simd_equal(a.columns[0], b.columns[0])
            && simd_equal(a.columns[1], b.columns[1])
            && simd_equal(a.columns[2], b.columns[2]);
    }

    void RenderTree::postLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, PostLayoutConstraints& constraints, bool ancestorMoved) {
        if (node->getDisplay() == Display::None) {
            return;
        }

        constraints.inheritedProperties.font = node->inheritedProperties.font;
        constraints.inheritedProperties.fontSize = node->inheritedProperties.fontSize;
        constraints.inheritedProperties.lineHeight = node->inheritedProperties.lineHeight;
        constraints.inheritedProperties.whiteSpace = node->inheritedProperties.whiteSpace;
        constraints.inheritedProperties.wordBreak = node->inheritedProperties.wordBreak;
        constraints.inheritedProperties.textAlign = node->inheritedProperties.textAlign;

        if (!hasDirty(node->dirtySelf, DirtyBits::PostLayout) && !ancestorMoved) {
            return;
        }
        instrumentation::recordRecompute(
            node->id,
            instrumentation::Phase::PostLayout,
            hasDirty(node->dirtySelf, DirtyBits::PostLayout)
                ? instrumentation::RecomputeReason::Dirty
                : instrumentation::RecomputeReason::AncestorRecomputed
        );

        auto& result = *node->layout;
        const auto& paddingBoxSize = result.sizeResult.paddingBoxSize;

        const bool hadPrevFinalized = node->finalized.has_value();
        layout::LayoutBox prevBorderBox{};
        layout::LayoutBox prevPaddingBox{};
        layout::LayoutBox prevInnerBox{};
        size_t prevClipCount = 0;
        std::visit([&](const auto& state) {
            if (!state.boxFragments.empty()) {
                prevBorderBox = state.boxFragments.front().computedBox;
                prevPaddingBox = state.boxFragments.front().computedPaddingBox;
                prevInnerBox = state.boxFragments.front().computedInnerBox;
            }
            prevClipCount = state.clipUniforms.size();
        }, result.layout);
        const simd_float3x3 prevTransform = node->transform;
        const float prevOpacity = node->effectiveOpacity;


        auto position = node->shared.position;
        simd_float2 resolvedDelta = constraints.containingBlock.origin;

        std::visit([&](auto& layout) {
            // reset computed box to local variants
            for (auto& fragment : layout.boxFragments) {
                fragment.computedBox = fragment.localComputedBox;
                fragment.computedPaddingBox = fragment.localComputedPaddingBox;
                fragment.computedInnerBox = fragment.localComputedInnerBox;
            }
            layout.atomOffsets = layout.localAtomOffsets;

            const auto localBounds = layout::boundingBox(layout.boxFragments).computedBox;
            const auto layoutInput = layout::toLayoutInput(node->shared, node->getDisplay());
            resolvedDelta = layout::resolvePosition(layout::PostLayoutPositionContext {
                .constraints = constraints,
                .layoutInput = layoutInput,
                .localBounds = localBounds,
                .localOffset = layout.localOffset,
                .margins = node->preLayout->resolvedMargins,
            });

            for (auto& fragment : layout.boxFragments) {
                fragment.computedBox.x += resolvedDelta.x;
                fragment.computedBox.y += resolvedDelta.y;
                fragment.computedPaddingBox.x += resolvedDelta.x;
                fragment.computedPaddingBox.y += resolvedDelta.y;
                fragment.computedInnerBox.x += resolvedDelta.x;
                fragment.computedInnerBox.y += resolvedDelta.y;
            }
            for (auto& offset : layout.atomOffsets) {
                offset.x += resolvedDelta.x;
                offset.y += resolvedDelta.y;
            }

            size_t clipCount = constraints.clipUniforms.size();
            if (position == Position::Absolute) {
                clipCount = constraints.absoluteContainingBlock.clipCount;
            } else if (position == Position::Fixed) {
                clipCount = constraints.fixedContainingBlock.clipCount;
            }
            layout.clipUniforms.assign(
                constraints.clipUniforms.begin(),
                constraints.clipUniforms.begin() + clipCount
            );

            // figure out CSS transform properties
            // firstly; we determine the transform origin
            const auto transformBounds = layout::boundingBox(layout.boxFragments).computedBox;
            simd_float2 transformOrigin {
                transformBounds.x + node->shared.transformOriginX.resolveOr(Size::px(transformBounds.width)),
                transformBounds.y + node->shared.transformOriginY.resolveOr(Size::px(transformBounds.height))
            };

            simd_float3x3 toTransformOrigin = matrix_identity_float3x3;
            toTransformOrigin.columns[2] = {-transformOrigin.x, -transformOrigin.y, 1.0f};

            simd_float3x3 fromTransformOrigin = matrix_identity_float3x3;
            fromTransformOrigin.columns[2] = {transformOrigin.x, transformOrigin.y, 1.0f};

            // we do NOT want to move the actual shape; the goal of a CSS transform is explicitly to modify geomertry
            // so we subtract the origin (right mat-mult), apply the transform, then readd the origin (left mat-mult)
            simd_float3x3 transform = animationManager.transform(node->animations[animation::Animatable::Translate], node->getTransform());
            simd_float3x3 localTransform = simd_mul(fromTransformOrigin, simd_mul(transform, toTransformOrigin));
        
            node->transform = simd_mul(constraints.transform, localTransform);
            node->inverseTransform = simd_inverse(node->transform);
            node->effectiveOpacity = constraints.opacity * animationManager.opacity(node->animations[animation::Animatable::Opacity], node->shared.opacity);

            node->atomized = node->element->postLayout(constraints, node->shared,*node->atomized, result.layout);
        }, result.layout);

        std::visit(Overloaded{
            [&](layout::BlockState& layout) {
            const auto& box = layout.boxFragments.front();

            // prepare child constraints; add clipping uniforms
            simd_float2 currPaddingOrigin = {
                box.computedPaddingBox.x,
                box.computedPaddingBox.y
            };


            simd_float2 currContentOrigin = {
                box.computedInnerBox.x,
                box.computedInnerBox.y
            };

            ContainingBlock childScrollport = constraints.scrollport;

            if (node->shared.overflow == Overflow::Scroll) {
                // compute scroll port size
                node->scrollViewportSize = {
                    box.computedPaddingBox.width,
                    box.computedPaddingBox.height
                };

                childScrollport = {
                    .origin = currPaddingOrigin,
                    .width = paddingBoxSize.width,
                    .height = paddingBoxSize.height
                };

                // adjust origins by scroll offsets
                float scrollX = constraints.inheritedProperties.direction == layout::Direction::rtl ? node->scrollOffset.x : -node->scrollOffset.x;

                currContentOrigin.x += scrollX;
                currContentOrigin.y -= node->scrollOffset.y;
                currPaddingOrigin.x += scrollX;
                currPaddingOrigin.y -= node->scrollOffset.y;
            }

            auto childConstraints = constraints;
            childConstraints.clipUniforms = layout.clipUniforms;
            childConstraints.transform = node->transform;
            childConstraints.opacity = node->effectiveOpacity;

            childConstraints.containingBlock = {
                .origin = currContentOrigin,
                .width = result.sizeResult.innerSize.width,
                .height = result.sizeResult.innerSize.height
            };

            childConstraints.scrollport = childScrollport;

            if (node->shared.overflow != Overflow::Visible) {
                childConstraints.textOverflow = node->shared.textOverflow;

                simd_float2 halfExtent {
                    box.computedPaddingBox.width * 0.5f,
                    box.computedPaddingBox.height * 0.5f
                };

                childConstraints.clipUniforms.push_back({
                    .rectCenter = {
                        box.computedPaddingBox.x + halfExtent.x,
                        box.computedPaddingBox.y + halfExtent.y
                    },
                    .halfExtent = halfExtent,
                    .cornerRadius = style::resolveCornerRadii(
                        node->shared,
                        box.computedBox.width,
                        box.computedBox.height
                    ),
                    .inverseTransform = node->inverseTransform
                });
            }

            if (position != Position::Static || node->shared.transform) {
                childConstraints.absoluteContainingBlock = {
                    .origin = currPaddingOrigin,
                    .width = paddingBoxSize.width,
                    .height = paddingBoxSize.height,
                    .clipCount = childConstraints.clipUniforms.size()
                };
            }

            if (node->shared.transform) {
                childConstraints.fixedContainingBlock = childConstraints.absoluteContainingBlock;
            }

            const bool childAncestorMoved = ancestorMoved
                || !hadPrevFinalized
                || !layoutBoxEqual(prevBorderBox, box.computedBox)
                || !layoutBoxEqual(prevPaddingBox, box.computedPaddingBox)
                || !layoutBoxEqual(prevInnerBox, box.computedInnerBox)
                || !matrixEqual(prevTransform, node->transform)
                || prevOpacity != node->effectiveOpacity
                || prevClipCount != layout.clipUniforms.size();

            // recurse
            for (auto& child : node->children) {
                postLayoutPhase(child.get(), frameInfo, childConstraints, childAncestorMoved);
            }


            // measure scrollable content and update scroll extent
            if (node->shared.overflow == Overflow::Scroll) {
                simd_float2 contentSize {0.0f, 0.0f};
                std::function<void(TreeNode*, bool, bool, simd_float3x3)> includeChildOverflow;
                includeChildOverflow = [&](TreeNode* child, bool absoluteContainingBlockEstablished, bool fixedContainingBlockEstablished, simd_float3x3 parentTransform) {
                    if (child->getDisplay() == Display::None) {
                        return;
                    }

                    std::visit([&](const auto& childLayout) {
                        // the overflow rules are a mess, but basically:
                        // if we have an absolute containing block established within the subtree starting with the overflowing container
                        // at the root; then recurse; else stop.
                        if (child->shared.position == Position::Absolute && !absoluteContainingBlockEstablished) {
                            return;
                        }
                        if (child->shared.position == Position::Fixed && !fixedContainingBlockEstablished) {
                            return;
                        }

                        const auto childBox = layout::boundingBox(childLayout.boxFragments).computedBox;

                        // here; we have to include overflow of transforms
                        simd_float2 transformOrigin {
                            childBox.x + child->shared.transformOriginX.resolveOr(Size::px(childBox.width)),
                            childBox.y + child->shared.transformOriginY.resolveOr(Size::px(childBox.height))
                        };

                        simd_float3x3 toTransformOrigin = matrix_identity_float3x3;
                        toTransformOrigin.columns[2] = {-transformOrigin.x, -transformOrigin.y, 1.0f};

                        simd_float3x3 fromTransformOrigin = matrix_identity_float3x3;
                        fromTransformOrigin.columns[2] = {transformOrigin.x, transformOrigin.y, 1.0f};

                        simd_float3x3 transform = animationManager.transform(child->animations[animation::Animatable::Translate], child->getTransform());
                        simd_float3x3 localTransform = simd_mul(fromTransformOrigin, simd_mul(transform, toTransformOrigin));
                        simd_float3x3 childTransform = simd_mul(parentTransform, localTransform);

                        float left = childBox.x;
                        float right = childBox.x + childBox.width;
                        float bottom = childBox.y + childBox.height;
                        simd_float3 transformedTopLeft = simd_mul(childTransform, simd_float3{left, childBox.y, 1.0f});
                        simd_float3 transformedTopRight = simd_mul(childTransform, simd_float3{right, childBox.y, 1.0f});
                        simd_float3 transformedBottomLeft = simd_mul(childTransform, simd_float3{left, bottom, 1.0f});
                        simd_float3 transformedBottomRight = simd_mul(childTransform, simd_float3{right, bottom, 1.0f});

                        // our scroll container must not *shrink*; thus, we take mins/max's for left/right/bot
                        left = std::min({left, transformedTopLeft.x, transformedTopRight.x, transformedBottomLeft.x, transformedBottomRight.x});
                        right = std::max({right, transformedTopLeft.x, transformedTopRight.x, transformedBottomLeft.x, transformedBottomRight.x});
                        bottom = std::max({bottom, transformedTopLeft.y, transformedTopRight.y, transformedBottomLeft.y, transformedBottomRight.y});

                        if (constraints.inheritedProperties.direction == layout::Direction::rtl) {
                            // rtl needs padding subtracted bc it starts from the RIGHT edge, (which includes both paddings)
                            contentSize.x = std::max(
                                contentSize.x,
                                currContentOrigin.x
                                    + node->scrollViewportSize.x
                                    - (box.computedPaddingBox.width - box.computedInnerBox.width)
                                    - left
                            );
                        } else {
                            contentSize.x = std::max(contentSize.x, right - currContentOrigin.x);
                        }

                        contentSize.y = std::max(contentSize.y, bottom - currContentOrigin.y);

                        if (child->shared.overflow != Overflow::Visible){
                            return;
                        }
                        
                        for (auto& grandchild : child->children) {
                            includeChildOverflow(
                                grandchild.get(),
                                absoluteContainingBlockEstablished || child->shared.position != Position::Static || child->shared.transform,
                                fixedContainingBlockEstablished || child->shared.transform,
                                childTransform
                            );
                        }
                    }, child->layout->layout);
                };

                bool absoluteContainingBlockEstablished = position != Position::Static || node->shared.transform;
                bool fixedContainingBlockEstablished = node->shared.transform.has_value();
                for (auto& child : node->children) {
                    includeChildOverflow(child.get(), absoluteContainingBlockEstablished, fixedContainingBlockEstablished, matrix_identity_float3x3);
                }

                // need to include padding after again so content size is correct
                node->scrollContentSize = {
                    std::max(
                        node->scrollViewportSize.x,
                        contentSize.x + (box.computedPaddingBox.width - box.computedInnerBox.width)
                    ),
                    std::max(
                        node->scrollViewportSize.y,
                        contentSize.y + (box.computedPaddingBox.height - box.computedInnerBox.height)
                    )
                };
            }
            },
            [&](layout::InlineState& layout) {
                auto childConstraints = constraints;
                childConstraints.clipUniforms = layout.clipUniforms;
                childConstraints.transform = node->transform;
                childConstraints.opacity = node->effectiveOpacity;
                if (position == Position::Relative) {
                    childConstraints.containingBlock.origin = resolvedDelta;
                }

                if (position != Position::Static || node->shared.transform) {
                    const auto bounds = layout::boundingBox(layout.boxFragments).computedPaddingBox;
                    childConstraints.absoluteContainingBlock = {
                        .origin = {bounds.x, bounds.y},
                        .width = bounds.width,
                        .height = bounds.height,
                        .clipCount = childConstraints.clipUniforms.size()
                    };
                }

                const auto newBounds = layout::boundingBox(layout.boxFragments);
                const bool childAncestorMoved = ancestorMoved
                    || !hadPrevFinalized
                    || !layoutBoxEqual(prevBorderBox, newBounds.computedBox)
                    || !layoutBoxEqual(prevPaddingBox, newBounds.computedPaddingBox)
                    || !matrixEqual(prevTransform, node->transform)
                    || prevOpacity != node->effectiveOpacity
                    || prevClipCount != layout.clipUniforms.size();

                for (auto& child : node->children) {
                    postLayoutPhase(child.get(), frameInfo, childConstraints, childAncestorMoved);
                }
            }
        }, result.layout);

        clearDirty(node, DirtyBits::PostLayout);
        node->dirtySelf |= DirtyBits::Finalize;
    }
    
    void RenderTree::finalizePhase(TreeNode* node, PostLayoutConstraints& constraints) {
        if (node->getDisplay() == Display::None) {
            return;
        }

        constraints.inheritedProperties.font = node->inheritedProperties.font;
        constraints.inheritedProperties.fontSize = node->inheritedProperties.fontSize;
        constraints.inheritedProperties.lineHeight = node->inheritedProperties.lineHeight;
        constraints.inheritedProperties.whiteSpace = node->inheritedProperties.whiteSpace;
        constraints.inheritedProperties.wordBreak = node->inheritedProperties.wordBreak;
        constraints.inheritedProperties.textAlign = node->inheritedProperties.textAlign;

        node->effectiveColor = animationManager.color(
            node->animations[animation::Animatable::Color],
            node->shared.color.value_or(constraints.inheritedProperties.color)
        );

        if (hasDirty(node->dirtySelf, DirtyBits::Finalize)) {
            instrumentation::recordRecompute(node->id, instrumentation::Phase::Finalize, instrumentation::RecomputeReason::Dirty);
            auto& atomized = *node->atomized;
            auto& layout = *node->layout;
            auto finalizedConstraints = constraints;
            finalizedConstraints.transform = node->transform;
            finalizedConstraints.opacity = node->effectiveOpacity;
            finalizedConstraints.backgroundColor = animationManager.color(node->animations[animation::Animatable::BackgroundColor], node->shared.backgroundColor);
            finalizedConstraints.inheritedProperties.color = node->effectiveColor;
            auto finalized = node->element->finalize(finalizedConstraints, node->shared, atomized, layout);
            node->finalized = finalized;
        }

        PostLayoutConstraints childConstraints = constraints;
        childConstraints.inheritedProperties.color = node->effectiveColor;

        for (auto& child : node->children) {
            finalizePhase(child.get(), childConstraints);
        }

        clearDirty(node, DirtyBits::Finalize);
    }

    TreeNode* RenderTree::hitTestRecursive(TreeNode* node, simd_float2 point) {
        auto startedAt = std::chrono::steady_clock::time_point{};
        if constexpr (instrumentation::enabled) {
            startedAt = std::chrono::steady_clock::now();
        }
        uint64_t nodesExamined = 0;
        TreeNode* hit = nullptr;

        if (node) {
            auto& renderOrder = sortedRenderOrder();
            for (auto it = renderOrder.rbegin(); it != renderOrder.rend(); ++it) {
                auto* candidate = *it;
                auto isInSubtree = node->paintPreorderIndex <= candidate->paintPreorderIndex && candidate->paintPostorderIndex <= node->paintPostorderIndex;
                if (!isInSubtree) {
                    continue;
                }

                if (candidate->metadata.anonymous) {
                    continue;
                }

                nodesExamined++;
                if (candidate->contains(point)) {
                    hit = candidate;
                    break;
                }
            }
        }

        if constexpr (instrumentation::enabled) {
            instrumentation::recordHitTest(
                nodesExamined,
                hit ? 1 : 0,
                std::chrono::steady_clock::now() - startedAt
            );
        }
        return hit;
    }

    std::vector<TreeNode*> RenderTree::hitTestAll(simd_float2 point) {
        auto startedAt = std::chrono::steady_clock::time_point{};
        if constexpr (instrumentation::enabled) {
            startedAt = std::chrono::steady_clock::now();
        }
        std::vector<TreeNode*> hits;
        auto& renderOrder = sortedRenderOrder();

        for (auto it = renderOrder.rbegin(); it != renderOrder.rend(); ++it) {
            if ((*it)->metadata.anonymous) {
                continue;
            }

            if ((*it)->contains(point)) {
                hits.push_back(*it);
            }
        }

        if constexpr (instrumentation::enabled) {
            instrumentation::recordHitTest(
                renderOrder.size(),
                hits.size(),
                std::chrono::steady_clock::now() - startedAt
            );
        }

        return hits;
    }
}
