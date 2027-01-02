//
//  layout.hpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#pragma once
#include "gui/rendering/fragment_types.hpp"
#include "gui/debug/printers.hpp"
#include "gui/platform/macos/metal_imports.hpp"
#include "gui/rendering/frame_info.hpp"
#include "gui/text/fonts.hpp"
#include "sizing.hpp"
#include "style.hpp"
#include "gui/text/text_bidi.hpp"
#include <algorithm>
#include <concepts>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <memory>
#include <format>
#include "margins.hpp"
#include "gui/platform/macos/appkit_extensions.hpp"
#include <any>
#include <unordered_map>
#include <string>
#include <utility>
#include <variant>
#include <vector>

class Renderer;

namespace layout {

    
    using FragmentID = uint64_t;

    struct Atomized {
        FragmentID id;
        std::vector<Atom> atoms;
        std::vector<Atom> drawableAtoms;
        bool usesDrawableAtoms{};
    };

    enum class InlineFlowKind : uint8_t {
        Text,
        Atomic,
        Open,
        Placeholder,
        Close,
        Block,
    };

    struct ResolvedLevel {
        uint8_t level{};
    };

    struct InheritedLevel {};

    using BidiLevel = std::variant<ResolvedLevel, InheritedLevel>;

    struct LineFragment {
        InlineFlowKind kind{};
        float width{};
        float height{};
        float ascent{};
        float descent{};
        float leadingMargin{};
        float trailingMargin{};
        size_t elementIndex{};
        size_t elementFragmentIndex{};
        size_t elementFragmentCount{};
        size_t atomStart{};
        size_t atomCount{};
        size_t textByteStart{};
        size_t textByteLength{};
        std::optional<BidiLevel> bidiLevel;
        size_t lineBoxIndex{};
        float offset{}; // relative x where fragment is placed in line box
    };

    struct LineBox {
        size_t fragmentStart{}; // index of the first fragment in the owning fragment vector
        size_t fragmentCount{}; // number of fragments
        float width{}; // width of line box (width of all fragments)
        float height{};
        float ascent{};
        float descent{};
    };

    struct InlineFragmentRange {
        size_t start{};
        size_t count{};
    };

    struct InlineFormattingContext {
        std::vector<LineFragment> fragments;
        std::vector<LineBox> lineBoxes;
        std::unordered_map<uint64_t, InlineFragmentRange> nodeFragments;

        std::vector<LineFragment> minFragments;
        std::vector<LineBox> minLineBoxes;
        std::unordered_map<uint64_t, InlineFragmentRange> minNodeFragments;

        std::vector<LineFragment> maxFragments;
        std::vector<LineBox> maxLineBoxes;
        std::unordered_map<uint64_t, InlineFragmentRange> maxNodeFragments;

        std::optional<IntrinsicSizes> intrinsicSizes;
    };

    struct InlineFormattingInput {
        std::shared_ptr<const InlineFormattingContext> context;
        uint64_t owner{};
        InlineFragmentRange fragments;
        InlineFragmentRange minFragments;
        InlineFragmentRange maxFragments;

        std::span<const LineFragment> lineFragments() const {
            if (!context || fragments.count == 0) return {};
            return std::span{context->fragments}.subspan(fragments.start, fragments.count);
        }

        std::span<const LineBox> lineBoxes() const {
            if (!context) return {};
            return context->lineBoxes;
        }

        std::span<const LineFragment> minLineFragments() const {
            if (!context || minFragments.count == 0) return {};
            return std::span{context->minFragments}.subspan(minFragments.start, minFragments.count);
        }

        std::span<const LineFragment> maxLineFragments() const {
            if (!context || maxFragments.count == 0) return {};
            return std::span{context->maxFragments}.subspan(maxFragments.start, maxFragments.count);
        }
    };

    struct FinalizedBase {};

    template <typename U>
    struct Finalized : FinalizedBase {
        FragmentID id;
        Atomized atomized;
        U uniforms;
    };
}

namespace layout {
    using style::AlignContent;
    using style::AlignItems;
    using style::AlignSelf;
    using style::ClipUniform;
    using style::Display;
    using style::FlexDirection;
    using style::FlexWrap;
    using style::JustifyContent;
    using style::JustifyItems;
    using style::JustifySelf;
    using style::Position;
    using style::SharedDescriptor;
    using style::Size;
    using style::TextOverflow;
    using style::TextAlign;
    using style::WhiteSpace;
    using style::WordBreak;

    struct EdgeIntent {
        Display edgeDisplayMode{Display::Block};
        float intent{};
        bool collapsable {};
    };

    enum class Direction {
        ltr,
        rtl
    };

    struct ReplacedAttributes {
        std::optional<Size> marginTop{}; 
        std::optional<Size> marginBottom{}; 
    };

    struct InheritedProperties {
        Direction direction{Direction::ltr};
        TextAlign textAlign{TextAlign::Start};
        simd_float4 color{1, 1, 1, 1};
        uint32_t font{0};
        Size fontSize{Size::pt(24.0f)};
        float lineHeight{1.0f};
        WhiteSpace whiteSpace{WhiteSpace::Normal};
        WordBreak wordBreak{WordBreak::Normal};

        bool operator==(const InheritedProperties& other) const {
            return direction == other.direction
                && textAlign == other.textAlign
                && simd_equal(color, other.color)
                && font == other.font
                && fontSize == other.fontSize
                && lineHeight == other.lineHeight
                && whiteSpace == other.whiteSpace
                && wordBreak == other.wordBreak;
        }
    };

    struct ContainingBlock {
        simd_float2 origin{};
        SizeState width{std::monostate{}};
        SizeState height{std::monostate{}};
        /*
        this is what css says about how out of flow elems are clipped:
        A descendant box is positioned absolutely, partly outside the box. 
        Such boxes are not always clipped by the overflow property on their ancestors; 
        specifically, they are not clipped by the overflow of any ancestor between 
        themselves and their containing block

        Thus; we establish a clip count and cap it whenever you reach an absolute/fixed elem; that avoids
        clipping via things between the node and its containing block
        */
        size_t clipCount{0};

        bool operator==(const ContainingBlock& other) const {
            return simd_equal(origin, other.origin)
                && width == other.width
                && height == other.height
                && clipCount == other.clipCount;
        }
    };

    struct FlowCursor {
        simd_float2 origin{};
        simd_float2 cursor{};
        EdgeIntent edgeIntent{};
        float prevInlineHeight{};
    };

    struct AtomizeConstraints {
        InheritedProperties inheritedProperties{};
        std::optional<bidi::TextBidiInput> textBidiInput;
    };

    struct PostLayoutConstraints {
        InheritedProperties inheritedProperties{};
        ContainingBlock containingBlock{};
        ContainingBlock absoluteContainingBlock{};
        ContainingBlock fixedContainingBlock{};
        ContainingBlock scrollport{};
        std::vector<ClipUniform> clipUniforms{};
        std::optional<TextOverflow&> textOverflow;
        simd_float3x3 transform{matrix_identity_float3x3};
        float opacity{1.0f};
        simd_float4 backgroundColor{0, 0, 0, 0};
    };

    struct Constraints {
        SizeState availableWidth{std::monostate{}};
        SizeState availableHeight{std::monostate{}};

        InheritedProperties inheritedProperties{};

        /*
            available size: can be determined and adjusted as pleases (i.e. by a second class layout resolver); starts as viewport
            absolute containing block: the nearest relative/fixed/transformed ancestor changes this; starts as viewport
            fixed containing block: viewport, or nearest transformed ancestor
        */
        ContainingBlock absoluteContainingBlock{};
        ContainingBlock fixedContainingBlock{};

        bool operator==(const Constraints&) const = default;
    };

    struct LayoutInput {
        Position position;
        Display display;
        Display computedDisplay;

        std::optional<Size> top, left, bottom, right;

        std::optional<Direction> direction; // overwrites inherited if specified
        std::optional<TextAlign> textAlign;

        Size marginTop, marginRight, marginBottom, marginLeft;

    };

    inline LayoutInput toLayoutInput(const SharedDescriptor& s, const std::optional<Display>& computedDisplay = std::nullopt) {
        LayoutInput li;
        li.position = s.position;
        li.display = s.display;
        li.computedDisplay = computedDisplay.value_or(s.display);
        li.top = s.top;
        li.left = s.left;
        li.bottom = s.bottom;
        li.right = s.right;
        li.textAlign = s.textAlign;
        li.marginTop = s.marginTop.value_or(s.margin);
        li.marginRight = s.marginRight.value_or(s.margin);
        li.marginBottom = s.marginBottom.value_or(s.margin);
        li.marginLeft = s.marginLeft.value_or(s.margin);
        return li;
    }

    struct PositionResolutionContext {
        const FlowCursor& flow;
        const Constraints& constraints;
        const LayoutInput& layoutInput;
        const SizeResult& sizeResult;
        const ResolvedMargins& margins;
    };


    simd_float2 resolvePosition(const PositionResolutionContext& ctx);


    using ChainID = uint64_t;

    struct MarginMetadata {
        std::optional<ChainID> topChainId;
        std::optional<ChainID> bottomChainId;
    };  

    struct PreLayoutResult {
        MarginMetadata marginMetadata;
        ResolvedMargins resolvedMargins;
    };

    struct LayoutBox {
        float x{}, y{};
        float width{}, height{};
    };

    struct PostLayoutPositionContext {
        const PostLayoutConstraints& constraints;
        const LayoutInput& layoutInput;
        const LayoutBox& localBounds;
        simd_float2 localOffset{};
        const ResolvedMargins& margins;
    };

    simd_float2 resolvePosition(const PostLayoutPositionContext& ctx);

    // first class layout modes: every node is laid out as block or inline
    struct BoxFragment {
        LayoutBox computedBox;
        LayoutBox localComputedBox;
        LayoutBox computedPaddingBox;
        LayoutBox localComputedPaddingBox;
        LayoutBox computedInnerBox;
        LayoutBox localComputedInnerBox;

        bool brokenTop{};
        bool brokenRight{};
        bool brokenBottom{};
        bool brokenLeft{};
    };

    struct FragmentBounds {
        LayoutBox computedBox;
        LayoutBox localComputedBox;
        LayoutBox computedPaddingBox;
        LayoutBox localComputedPaddingBox;
    };

    inline FragmentBounds boundingBox(const std::vector<BoxFragment>& fragments) {
        if (fragments.empty()) {
            return {};
        }

        LayoutBox border = fragments.front().computedBox;
        LayoutBox localBorder = fragments.front().localComputedBox;
        LayoutBox padding = fragments.front().computedPaddingBox;
        LayoutBox localPadding = fragments.front().localComputedPaddingBox;

        for (const auto& fragment : fragments) {
            const float localBorderRight = std::max(localBorder.x + localBorder.width, fragment.localComputedBox.x + fragment.localComputedBox.width);
            const float localBorderBottom = std::max(localBorder.y + localBorder.height, fragment.localComputedBox.y + fragment.localComputedBox.height);
            localBorder.x = std::min(localBorder.x, fragment.localComputedBox.x);
            localBorder.y = std::min(localBorder.y, fragment.localComputedBox.y);
            localBorder.width = localBorderRight - localBorder.x;
            localBorder.height = localBorderBottom - localBorder.y;

            const float localPaddingRight = std::max(localPadding.x + localPadding.width, fragment.localComputedPaddingBox.x + fragment.localComputedPaddingBox.width);
            const float localPaddingBottom = std::max(localPadding.y + localPadding.height, fragment.localComputedPaddingBox.y + fragment.localComputedPaddingBox.height);
            localPadding.x = std::min(localPadding.x, fragment.localComputedPaddingBox.x);
            localPadding.y = std::min(localPadding.y, fragment.localComputedPaddingBox.y);
            localPadding.width = localPaddingRight - localPadding.x;
            localPadding.height = localPaddingBottom - localPadding.y;

            const float borderRight = std::max(border.x + border.width, fragment.computedBox.x + fragment.computedBox.width);
            const float borderBottom = std::max(border.y + border.height, fragment.computedBox.y + fragment.computedBox.height);
            border.x = std::min(border.x, fragment.computedBox.x);
            border.y = std::min(border.y, fragment.computedBox.y);
            border.width = borderRight - border.x;
            border.height = borderBottom - border.y;

            const float paddingRight = std::max(padding.x + padding.width, fragment.computedPaddingBox.x + fragment.computedPaddingBox.width);
            const float paddingBottom = std::max(padding.y + padding.height, fragment.computedPaddingBox.y + fragment.computedPaddingBox.height);
            padding.x = std::min(padding.x, fragment.computedPaddingBox.x);
            padding.y = std::min(padding.y, fragment.computedPaddingBox.y);
            padding.width = paddingRight - padding.x;
            padding.height = paddingBottom - padding.y;
        }

        return {
            .computedBox = border,
            .localComputedBox = localBorder,
            .computedPaddingBox = padding,
            .localComputedPaddingBox = localPadding
        };
    }

    struct BlockState {
        // atom geometry
        std::vector<simd_float2> atomOffsets;
        std::vector<simd_float2> localAtomOffsets;
        std::vector<simd_float2> drawableAtomOffsets;

        // inline results
        InlineFormattingInput inlineFormatting;
        float prevInlineHeight{};

        std::vector<BoxFragment> boxFragments;

        simd_float2 localOffset{};
        bool outOfFlow; // don't change siblings
        EdgeIntent edgeIntent;

        std::vector<ClipUniform> clipUniforms {};
    };

    struct InlineState {
        // atom geometry
        std::vector<simd_float2> atomOffsets;
        std::vector<simd_float2> localAtomOffsets;
        std::vector<simd_float2> drawableAtomOffsets;

        // inline results
        InlineFormattingInput inlineFormatting;
        float prevInlineHeight{};

        std::vector<BoxFragment> boxFragments;

        simd_float2 localOffset{};
        simd_float2 siblingCursor{};
        FlowCursor childFlow{};
        bool outOfFlow; // don't change siblings
        EdgeIntent edgeIntent;

        std::vector<ClipUniform> clipUniforms {};

        // inline formatting knows these while it lays the fragments out
        std::optional<IntrinsicSizes> widthIntrinsicSizes;
        std::optional<IntrinsicSizes> heightIntrinsicSizes;
    };

    template <typename S>
    concept LayoutStateType = requires(S state) {
        { state.atomOffsets } -> std::same_as<std::vector<simd_float2>&>;
        { state.localAtomOffsets } -> std::same_as<std::vector<simd_float2>&>;
        { state.drawableAtomOffsets } -> std::same_as<std::vector<simd_float2>&>;
        { state.inlineFormatting } -> std::same_as<InlineFormattingInput&>;
        { state.prevInlineHeight } -> std::same_as<float&>;
        { state.boxFragments } -> std::same_as<std::vector<BoxFragment>&>;
        { state.localOffset } -> std::same_as<simd_float2&>;
        { state.outOfFlow } -> std::same_as<bool&>;
        { state.edgeIntent } -> std::same_as<EdgeIntent&>;
        { state.clipUniforms } -> std::same_as<std::vector<ClipUniform>&>;
    };

    using LayoutState = std::variant<BlockState, InlineState>;

    struct ElementLayout {
        LayoutState layout;
        Constraints childConstraints;
    };

    struct LayoutResult {
        LayoutState layout;
        SizeResult sizeResult;
        std::optional<IntrinsicSizes> intrinsicSizes;
    };


    struct LayoutEngine {
        static ResolvedMargins resolveAutoMargins(
            const LayoutInput& li,
            const ReplacedAttributes& replacedAttributes,
            const SizeState& availableWidth,
            float contentWidth
        );

        // relative, block/inline
        static ElementLayout layoutBlockNormalFlow(Constraints& constraints, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout layoutInlineNormalFlow(Constraints& constraints, const FlowCursor& flow, const InlineFormattingInput& inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout resolveNormalFlow(Constraints& constraints, const FlowCursor* flow, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);

        // fixed and absolute, block/inline
        static ElementLayout layoutBlockOutOfFlow(Constraints& constraints, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout layoutInlineOutOfFlow(Constraints& constraints, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout resolveOutOfFlow(Constraints& constraints, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);

        static ElementLayout resolve(Constraints& constraints, const FlowCursor* flow, const InlineFormattingInput* inlineFormatting, LayoutInput& layoutInput, const ResolvedMargins& margins, Atomized& atomized, const SizeResult& sizeResult);
    };

    std::optional<IntrinsicSizes> blockPass(
        tree::RenderTree& tree, tree::TreeNode* node, const FrameInfo& frameInfo, BlockState& state,
        Constraints childConstraints, const SizeRequest& sizeRequest, const SizeResult& sizeResult,
        bool mutate, std::unordered_map<size_t, SizeResult>& sizeCache);

    std::optional<IntrinsicSizes> inlinePass(
        tree::RenderTree& tree, tree::TreeNode* node, const FrameInfo& frameInfo, InlineState& state,
        Constraints childConstraints, const SizeRequest& sizeRequest,
        bool mutate, std::unordered_map<size_t, SizeResult>& sizeCache);
}
