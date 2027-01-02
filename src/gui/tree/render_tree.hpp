#pragma once

#include "tree_node.hpp"
#include "gui/layout/flex.hpp"
#include "gui/layout/grid.hpp"
#include "gui/debug/instrumentation.hpp"
#include "gui/layout/layout.hpp"
#include "gui/server/channels.hpp"
#include "gui/rendering/renderer_constants.hpp"
#include "gui/text/bidi.hpp"
#include <expected>
#include <memory>
#include <source_location>
#include <unordered_map>
#include <variant>
#include <vector>

namespace tree {
    using elements::ElementType;
    using elements::ProcessorType;
    using layout::AtomizeConstraints;
    using layout::ChainID;
    using layout::Constraints;
    using layout::LayoutEngine;
    using layout::PostLayoutConstraints;
    using gui::UIContext;

    struct RenderTree {
        template<ElementType E, typename P>
            requires ProcessorType<P, typename E::StorageType, typename E::DescriptorType, typename E::UniformsType>
        TreeNode* createRoot(E elem, P& processor) {
            elementTree = std::make_unique<TreeNode>(std::move(elem), processor);
            nodesById[elementTree->id] = elementTree.get();
            return elementTree.get();
        }
        
        TreeNode* getRoot() { return elementTree.get(); }
        
        bool requiresFrame(const FrameInfo& frameInfo) const;
        AppliedWrites applyWrites(UIContext& ctx);
        void publishSnapshot();
        void update(const FrameInfo& frameInfo, uint64_t frameIndex);
        void render(MTL::RenderCommandEncoder* encoder); 
        void markDirty(std::source_location source = std::source_location::current());
        void markDirty(
            TreeNode* node,
            DirtyBits bits,
            std::source_location source = std::source_location::current()
        );
        void markSubtreeDirty(TreeNode* node, DirtyBits bits);

        void removeNode(TreeNode* node, std::source_location source = std::source_location::current());

        TreeNode* hitTestRecursive(TreeNode* node, simd_float2 point);
        std::vector<TreeNode*> hitTestAll(simd_float2 point);

        void fixupPhase(TreeNode* node);

        std::expected<void, bidi::BidiError> atomizePhase(
            TreeNode* node,
            AtomizeConstraints& constraints
        );

        void preLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints);

        
        void layoutPhase(
            TreeNode* node,
            const FrameInfo& frameInfo,
            Constraints constraints
        );
    
        void postLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, PostLayoutConstraints& constraints, bool ancestorMoved = false);

        void finalizePhase(TreeNode* node, PostLayoutConstraints& constraints);

        void invalidateLayoutCache(TreeNode* node);
        std::optional<IntrinsicResult> lookupIntrinsicCache(uint64_t nodeId, const Constraints& constraints, const SizeRequest& req) const;
        void storeIntrinsicCache(uint64_t nodeId, const Constraints& constraints, const SizeRequest& req, const IntrinsicResult& result);

        layout::LayoutResult layoutRecursive(
            TreeNode* node,
            const FrameInfo& frameInfo,
            Constraints constraints,
            bool mutate,
            std::optional<SizeRequest> sizeRequestOverride = std::nullopt,
            std::optional<IntrinsicRequest> intrinsicWidthRequestOverride = std::nullopt,
            std::optional<IntrinsicRequest> intrinsicHeightRequestOverride = std::nullopt,
            const layout::FlowCursor* flow = nullptr,
            const layout::InlineFormattingInput* inlineFormatting = nullptr
        );

        animation::AnimationManager animationManager;
        std::unordered_map<uint64_t, TreeNode*> nodesById;
        std::unordered_map<uint64_t, std::unique_ptr<TreeNode>> detachedNodes;
        WriteChannel writeChannel;
        SnapshotChannel snapshotChannel;
    private:
        bool isFrameInfoChanged(const FrameInfo& frameInfo) const;
        void scheduleAnimations(TreeNode* node);
        bool subtreeHasDirty(TreeNode* node, DirtyBits bits) const;
        const std::vector<TreeNode*>& sortedRenderOrder();

        bool needsUpdate{true};
        std::optional<FrameInfo> lastFrameInfo;
        uint64_t layoutGeneration{0};
        bool renderOrderDirty{true};
        std::vector<TreeNode*> renderOrderCache;


        Constraints rootConstraints;
        std::unordered_map<ChainID, CollapsedChain> collapsedChainMap;
        ChainID nextChainId = 0;

        std::unique_ptr<TreeNode> elementTree;
        std::vector<std::unique_ptr<TreeNode>> pendingDeletes;

        struct LayoutCacheEntry {
            Constraints constraints;
            std::optional<SizeRequest> sizeRequestOverride;
            std::optional<IntrinsicRequest> intrinsicWidthRequestOverride;
            std::optional<IntrinsicRequest> intrinsicHeightRequestOverride;

            bool operator==(const LayoutCacheEntry&) const = default;
        };

        struct IntrinsicCacheEntry {
            Constraints constraints;
            SizeRequest request;
            IntrinsicResult result;
        };

        struct NodeCache {
            static constexpr size_t MaxIntrinsicEntries = 16;
            std::optional<LayoutCacheEntry> layout;
            std::vector<IntrinsicCacheEntry> intrinsics;
            uint8_t nextIntrinsicSlot{0};
        };

        bool lookupLayoutCache(uint64_t nodeId, const LayoutCacheEntry& entry) const;
        void storeLayoutCache(uint64_t nodeId, LayoutCacheEntry entry);

        std::unordered_map<uint64_t, NodeCache> nodeCache;
    };
}
