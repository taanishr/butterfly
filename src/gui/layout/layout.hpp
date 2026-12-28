//
//  layout.hpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#pragma once
#include "gui/rendering/fragment_types.hpp"
#include "gui/debug/printers.hpp"
#include "gui/rendering/metal_imports.hpp"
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

    struct Placed {
        FragmentID id;
        std::vector<AtomPlacement> placements;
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
        Placed placed;
        U uniforms;
    };


    /* layout stuff */
    // --------------------------- Layout / positioning constraints ---------------------------
    //
    // NOTE: units are in frame pixels (layout space) unless stated otherwise. "Available
    // width" means the width inside the containing block after padding and borders are applied.
    //
    // ATOM LIFECYCLE (important):
    //  - Pre-atomize: produce indivisible content atoms (glyphs, images, shape quads). Each
    //    atom MUST include: ownerNodeId, intrinsicRect (w,h), styleId (resolved/inherited),
    //    and atom metadata index (glyph/SDF index).
    //  - Layout: consume content atoms (intrinsic sizes) to build line boxes and compute
    //    final layout boxes (content/padding/border) and clip rects. Do NOT emit new content
    //    atoms here.
    //  - Finalize: ONLY for multi-atom nodes (text), compute derived box-level atoms (e.g.
    //    a single background rect for the text node = union of placed glyph rects) and
    //    patch content atoms' final positions. Finalize must NOT affect layout results.
    //
    // ---------------------------------------------------------------------------------------


    // relative needs:
    /*
        - Participate in normal flow; influence siblings via the running cursor.
        - Maintain a running cursor (x,y) within the containing block during placement.
        - Block children:
            - Always start on a new line (cursor.x reset to line start).
            - Advance cursor.y by the block’s total outer height (content + padding + border).
        - Inline children:
            - Participate in inline formatting context.
            - Create/extend line boxes; place content atoms greedily into the current line box
              until "available width" is exceeded, then break to a new line box.
        - Affects siblings: in-flow; its final box must be included when determining subsequent
          in-flow placement.
    */


    // absolute needs:
    /*
        - Out-of-flow: does not affect siblings or the parent cursor.
        - Containing block selection:
            - nearest ancestor with position != static (i.e. positioned ancestor) -> containing block
            - otherwise -> root frame.
        - Position coordinates are relative to the containing block origin (top-left by default).
        - Internal layout (for its children) still uses inline/block semantics and the same
          line-box logic, but the "available width" is the containing block's inner width.
        - Shrink-to-fit for inline absolute boxes:
            - Compute minContentWidth and maxContentWidth for the node.
            - resolvedWidth = min( max(minContentWidth, availableWidth), maxContentWidth ).
            - If minContentWidth > availableWidth => inline internal layout degenerates to
              block-like stacking (vertical flow of line boxes).
        - Absolute elements must carry owner/style and be atomized as content atoms; any
          background/box rect for the absolute node is emitted in Finalize after layout.
    */


    // fixed needs:
    /*
        - Out-of-flow: does not affect siblings or the parent cursor.
        - Containing block: the viewport (screen). Coordinates are relative to viewport origin.
        - Requires awareness of viewport dimensions (screenWidth/screenHeight) as available space.
        - Internal layout respects inline vs block semantics; shrink-to-fit applies the same way:
            - If minContentWidth > viewportAvailableWidth => degenerate to block-like stacking.
        - Position and final atom placement are independent of scrolling of any containing block.
    */


    // inline needs:
    /*
        - Participate in inline formatting context inside the containing block.
        - Produce and extend line boxes (implement an initial greedy line-breaker).
        - Width behavior: content-determined for inline boxes; use shrink-to-fit when required
          (see absolute/fixed rules for formula).
        - Height is determined by line box stacking (sum of line heights + vertical gaps).
        - Content atoms (glyphs/images) are the unit of breaking; atom sizes are intrinsic and
          must be used by the line-box algorithm.
    */


    // block needs:
    /*
        - Always start on a new line in normal flow.
        - Default horizontal sizing: occupy the containing block's available width (i.e. do not
          shrink-to-fit for block-level elements unless explicitly sized).
        - Height may span multiple line boxes (wrapped inline content).
        - Visual box (background / border / radius) is a single box-level rect that spans the
          node's computed width and full height. This is emitted in Finalize (text-only or any
          multi-atom node that needs a box) and uses the node's resolvedStyle (background/border).
        - Content atoms do NOT define the block's visual extent; layout computes the block box
          then finalize emits the box atom that the renderer uses for background/border SDFs.
    */


    // ----------------------------- Additional precise invariants ----------------------------
    //
    // - Atoms never decide style: every atom references ownerNodeId -> renderer looks up the
    //   resolvedStyle/styleId for uniforms. Style inheritance must be resolved in the style pass.
    // - Stacking contexts/paint order: determine during layout/finalize (stacking context creation
    //   rules are separate). Finalize produces a paint-ordered atom list referencing node/ctx.
    // - Text-only finalization: only nodes that expanded into multiple atoms (e.g., text glyph runs)
    //   require emission of an additional box atom that is derived from layout (union of glyph rects).
    // - Coordinate spaces: layout positions are frame-space; fixed positions are viewport-space.
    // - Degeneration rule (explicit): "degenerate to block-like stacking" means inline formatting
    //   for that node falls back to vertical stacking of line boxes (the node remains out-of-flow).
    //
    // ------------------------------------------------------------------------------------------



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
        simd_float2 flowOffset{};
    };

    struct Constraints {
        simd_float2 origin{};
        simd_float2 cursor{};
        SizeState availableWidth{std::monostate{}};
        SizeState availableHeight{std::monostate{}};

        InheritedProperties inheritedProperties{};

        /*
            containing block vs absolute containing block vs available size

            available size: can be determined and adjusted as pleases (i.e. by a second class layout resolver); starts as viewport
            containing block: always the nearest block ancesstor (mostly equivalent to available size); starts as viewport
            absolute containing block: the nearest relative/fixed/ancestor changes this; starts as viewport

            used primarily in post layout for positioning adjustments

            the coordinate space is local during layout and later becomes global during post layout
        */
        FrameInfo frameInfo{}; // viewport size (for fixed)
        ContainingBlock containingBlock{}; // for normal flow: parent content box
        ContainingBlock absoluteContainingBlock{}; // for absolute: nearest positioned ancestor (or nearest transformed)
        ContainingBlock fixedContainingBlock{}; // for fixed: viewport, or nearest transformed ancestor
        ContainingBlock scrollport{}; // nearest scroll container's padding box

        EdgeIntent edgeIntent{};

        InlineFormattingInput inlineFormatting {};
        std::optional<bidi::TextBidiInput> textBidiInput;

        ReplacedAttributes replacedAttributes {};

        ResolvedMargins resolvedMargins {};

        std::optional<Display> computedDisplay;
        std::optional<Display> parentDisplay;

        float prevInlineHeight{};
        std::vector<ClipUniform> clipUniforms {};

        std::optional<TextOverflow&> textOverflow;

        simd_float3x3 transform {matrix_identity_float3x3};
        float opacity{1.0f};
        simd_float4 backgroundColor{0, 0, 0, 0};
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
        simd_float2 currentCursor;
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

        simd_float2 siblingCursor;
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

        simd_float2 siblingCursor;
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
        { state.siblingCursor } -> std::same_as<simd_float2&>;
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
        static ElementLayout layoutBlockNormalFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout layoutInlineNormalFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout resolveNormalFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);

        // fixed and absolute, block/inline
        static ElementLayout layoutBlockOutOfFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout layoutInlineOutOfFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);
        static ElementLayout resolveOutOfFlow(Constraints& constraints, simd_float2 currentCursor, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);

        static ElementLayout resolve(Constraints& constraints, LayoutInput& layoutInput, Atomized& atomized, const SizeResult& sizeResult);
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
