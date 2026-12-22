#pragma once

#include "tree_node.hpp"
#include "layout/flex.hpp"
#include "layout/grid.hpp"
#include "instrumentation.hpp"
#include "layout/layout.hpp"
#include "protocol/messages.hpp"
#include "renderer_constants.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <source_location>
#include <unordered_map>
#include <variant>
#include <vector>

namespace tree {
    using elements::ElementType;
    using elements::ProcessorType;
    using layout::ChainID;
    using layout::Constraints;
    using layout::LayoutEngine;
    using runtime::UIContext;

    using WriteResult = std::variant<std::monostate, uint64_t, Failure>;

    struct WriteChannel {
        std::vector<messages::Write> writes;
        std::vector<WriteResult> results;
        std::atomic<bool> ready{false};
    };

    struct ReleaseWrites {
        void operator()(WriteChannel* channel) const {
            channel->ready.store(false);
            channel->ready.notify_one();
        }
    };

    using AppliedWrites = std::unique_ptr<WriteChannel, ReleaseWrites>;

    struct NodeSnapshot {
        SharedDescriptor shared;
        layout::LayoutBox box{};
        simd_float3x3 transform;
        simd_float2 scrollOffset;
        std::optional<int64_t> zIndex;
        std::optional<std::string> text;
        std::optional<std::string> source;
        std::array<std::optional<animation::AnimationState>, animation::Animatable::Count> animations;
    };

    struct Snapshot {
        std::unordered_map<uint64_t, NodeSnapshot> nodes;
    };

    struct SnapshotChannel {
        void store(std::shared_ptr<const Snapshot> next) {
            std::lock_guard lock{mutex};
            current.swap(next);
        }

        std::shared_ptr<const Snapshot> load() {
            std::lock_guard lock{mutex};
            return current;
        }

        std::mutex mutex;
        std::shared_ptr<const Snapshot> current{std::make_shared<const Snapshot>()};
    };

    struct RenderTree {
        template<ElementType E, typename P>
            requires ProcessorType<P, typename E::StorageType, typename E::DescriptorType, typename E::UniformsType>
        TreeNode* createRoot(UIContext& ctx, E elem, P& processor) {
            elementTree = std::make_unique<TreeNode>(ctx, std::move(elem), processor);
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

        void removeNode(TreeNode* node, std::source_location source = std::source_location::current());

        TreeNode* hitTestRecursive(TreeNode* node, simd_float2 point);
        std::vector<TreeNode*> hitTestAll(simd_float2 point);

        void fixupPhase(TreeNode* node);

        Result<void> atomizePhase(
            TreeNode* node,
            Constraints& constraints
        );

        void preLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints);

        
        void layoutPhase(
            TreeNode* node,
            const FrameInfo& frameInfo,
            Constraints constraints
        );
    
        void postLayoutPhase(TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints);

        void placePhase(TreeNode* node, const FrameInfo& frameInfo, Constraints& constraints);
        void finalizePhase(TreeNode* node, Constraints& constraints);

        layout::LayoutResult layoutRecursive(
            TreeNode* node,
            const FrameInfo& frameInfo,
            Constraints constraints,
            bool mutate,
            std::optional<SizeRequest> sizeRequestOverride = std::nullopt,
            std::optional<IntrinsicRequest> intrinsicWidthRequestOverride = std::nullopt,
            std::optional<IntrinsicRequest> intrinsicHeightRequestOverride = std::nullopt
        );

        animation::AnimationManager animationManager;
        std::unordered_map<uint64_t, TreeNode*> nodesById;
        std::unordered_map<uint64_t, std::unique_ptr<TreeNode>> detachedNodes;
        WriteChannel writeChannel;
        SnapshotChannel snapshotChannel;
    private:
        bool isFrameInfoChanged(const FrameInfo& frameInfo) const;
        ConstraintsKey makeConstraintsKey(const Constraints& constraints) const;
        instrumentation::RecomputeReason recomputeReason(
            TreeNode* node,
            DirtyBits bit,
            const ConstraintsKey& incomingKey
        ) const;
        void markSubtreeDirty(TreeNode* node, DirtyBits bits);
        void clearDirty(TreeNode* node);
        bool subtreeHasDirty(TreeNode* node, DirtyBits bits) const;
        const std::vector<TreeNode*>& sortedRenderOrder();

        bool needsUpdate{true};
        // Retain dirty bits briefly after a mutation so every FrameBufferedBuffer slot
        // receives the new retained data before the node becomes clean.
        uint64_t pendingFrameBufferWrites{MaxOutstandingFrameCount};
        std::optional<FrameInfo> lastFrameInfo;
        uint64_t layoutGeneration{0};
        bool renderOrderDirty{true};
        std::vector<TreeNode*> renderOrderCache;


        Constraints rootConstraints;
        simd_float2 rootCursor;
        std::unordered_map<ChainID, CollapsedChain> collapsedChainMap;
        ChainID nextChainId = 0;

        std::unique_ptr<TreeNode> elementTree;
        std::vector<std::unique_ptr<TreeNode>> pendingDeletes;

        std::unordered_map<ConstraintsKey, layout::LayoutResult> layoutCache;
        std::unordered_map<size_t, SizeResult> sizeCache;
    };

    void dissolveAnonymousBoxes(RenderTree& tree, TreeNode* parent);
}
