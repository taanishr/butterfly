#include "gui/tree/tree_node.hpp"
#include "common/hash_combine.hpp"
#include "layout.hpp"
#include "common/overloaded.hpp"
#include "gui/tree/render_tree.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <optional>
#include <print>
#include <utility>
#include <variant>

// hash helpers

constexpr size_t HsIdxMonostate = 0;
constexpr size_t HsIdxSize = 1;
constexpr size_t HsIdxFloat = 2;
constexpr size_t HsIdxSizeError = 3;
auto hashSize(const SizeState& size, std::size_t key) -> std::size_t {
    std::uint64_t packed = std::uint64_t(size.index()) << 40;

    // this is 2x faster than the varaint check; bc compilers are bad at std::variant visiting
    // i only fix this here and not elsewhere bc this is called at a way higher frequency
    switch (size.index()) {
        case HsIdxMonostate: {
            break;
        }
        case HsIdxSize: {
            const auto& value = *std::get_if<style::Size>(&size);
            packed |= std::uint64_t(value.unit) << 32 | std::bit_cast<std::uint32_t>(value.value);
            break;
        }
        case HsIdxFloat: {
            packed |= std::bit_cast<std::uint32_t>(*std::get_if<float>(&size));
            break;
        }
        case HsIdxSizeError: {
            packed |= std::uint64_t(*std::get_if<SizeError>(&size));
            break;
        }
    }

    hash_combine(key, packed);
    return key;
};

auto hashSizePair(const SizePair& size, std::size_t key) -> std::size_t {
    key = hashSize(size.width, key);
    return hashSize(size.height, key);
}

auto hashSizeRequest(const SizeRequest& sizeRequest, std::size_t key) -> std::size_t {
    hash_combine(key, sizeRequest.position);

    key = hashSizePair(sizeRequest.specified, key);
    key = hashSizePair(sizeRequest.override, key);
    key = hashSizePair(sizeRequest.minimum, key);
    key = hashSizePair(sizeRequest.maximum, key);
    key = hashSizePair(sizeRequest.available, key);

    hash_combine(key, sizeRequest.top.has_value());
    if (sizeRequest.top.has_value()) {
        key = hashSize(*sizeRequest.top, key);
    }

    hash_combine(key, sizeRequest.right.has_value());
    if (sizeRequest.right.has_value()) {
        key = hashSize(*sizeRequest.right, key);
    }

    hash_combine(key, sizeRequest.bottom.has_value());
    if (sizeRequest.bottom.has_value()) {
        key = hashSize(*sizeRequest.bottom, key);
    }

    hash_combine(key, sizeRequest.left.has_value());
    if (sizeRequest.left.has_value()) {
        key = hashSize(*sizeRequest.left, key);
    }

    key = hashSize(sizeRequest.paddingTop, key);
    key = hashSize(sizeRequest.paddingRight, key);
    key = hashSize(sizeRequest.paddingBottom, key);
    key = hashSize(sizeRequest.paddingLeft, key);
    key = hashSize(sizeRequest.borderTop, key);
    key = hashSize(sizeRequest.borderRight, key);
    key = hashSize(sizeRequest.borderBottom, key);
    key = hashSize(sizeRequest.borderLeft, key);

    hash_combine(key, sizeRequest.margins.top);
    hash_combine(key, sizeRequest.margins.right);
    hash_combine(key, sizeRequest.margins.bottom);
    hash_combine(key, sizeRequest.margins.left);

    hash_combine(key, sizeRequest.aspectRatio.has_value());
    if (sizeRequest.aspectRatio.has_value()) {
        hash_combine(key, *sizeRequest.aspectRatio);
    }

    hash_combine(key, sizeRequest.automaticWidth);
    hash_combine(key, sizeRequest.automaticHeight);
    hash_combine(key, sizeRequest.automaticMinimumWidth);
    hash_combine(key, sizeRequest.automaticMinimumHeight);

    hash_combine(key, sizeRequest.intrinsicWidthRequest.has_value());
    if (sizeRequest.intrinsicWidthRequest.has_value()) {
        hash_combine(key, *sizeRequest.intrinsicWidthRequest);
    }
    hash_combine(key, sizeRequest.intrinsicHeightRequest.has_value());
    if (sizeRequest.intrinsicHeightRequest.has_value()) {
        hash_combine(key, *sizeRequest.intrinsicHeightRequest);
    }

    hash_combine(key, sizeRequest.resolvingIntrinsicWidth);
    hash_combine(key, sizeRequest.resolvingIntrinsicHeight);
    return key;
}

// circular problem:
// constraints -> determine request
// but intrinsic SizeSpec measurement -> requires constraints that largely mirror existing ones?
// so define a clear separation.
// thats fine, bc both of them are separate 

auto calculateSize(const SizeState& size, const SizeState& available) -> SizeState {
    return std::visit(Overloaded{
        [&](const style::Size& size) -> SizeState {
            switch (size.unit) {
                case style::Unit::Px:
                    return size.value;
                case style::Unit::Pt:
                    return size.value;
                case style::Unit::Auto:
                    return style::SizeError::Auto;
                case style::Unit::Fr:
                    return style::SizeError::FractionRequiresContext;
                case style::Unit::MinContent:
                case style::Unit::MaxContent:
                case style::Unit::FitContent:
                    return style::SizeError::ContentDependent;
                case style::Unit::Percent: {
                    SizeState calculatedAvailable = calculateSize(available, std::monostate{});

                    return std::visit(Overloaded{
                        [&](float availableSize) -> SizeState {
                            return size.value * availableSize;
                        },
                        [](std::monostate) -> SizeState {
                            return style::SizeError::IndefiniteBasis;
                        },
                        [](style::SizeError error) -> SizeState {
                            switch (error) {
                                case style::SizeError::ContentDependent:
                                case style::SizeError::FractionRequiresContext:
                                case style::SizeError::Auto:
                                    return error;
                                case style::SizeError::IndefiniteBasis:
                                    return style::SizeError::IndefiniteBasis;
                            }

                            return style::SizeError::IndefiniteBasis;
                        },
                        [](const style::Size&) -> SizeState {
                            return style::SizeError::IndefiniteBasis;
                        }
                    }, calculatedAvailable);
                }
            }

            return std::monostate{};
        },
        [](const auto& other) -> SizeState {
            return SizeState{other};
        }
    }, size);
}

// IMPL

// given a set of rules, resolve the width and height
// specified
// resolve width
//   - specified or intrinsic
//   - automatic from opposing insets
//   - automatic using available size
//   - automatic using border box size
// resolve height
//   - specified or intrinsic
//   - automatic from opposing insets
//   - automatic using available size
//   - automatic using border box size
// needs to be imbued with ctx
auto resolveWidth(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.width);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);
    
    // return specified right away
    if (!error) {
        return resolved;
    }


    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicWidth(size, *intrinsic, req);
    }

    // if our resulting size is automatic
    if (*error == SizeError::Auto) {
        // then, branch from here
        // are we *out of flow* and do we have insets?
        bool outOfFlow = req.position == style::Position::Absolute || req.position == style::Position::Fixed;
        bool opposingInsets = req.left.has_value() && req.right.has_value();

        // are we content sizing?
        if (req.automaticWidth == AutomaticSizing::UseContent && !(outOfFlow && opposingInsets)) {
            if (!intrinsic || !std::holds_alternative<float>(intrinsic->maximum)) {
                return SizeError::ContentDependent;
            }
            
            return intrinsic->maximum;
        }
        
        // are we avail sizing?
        // first, refine the available size
        SizeState available = calculateSize(req.available.width, std::monostate{});
        const auto* availableWidth = std::get_if<float>(&available);

        if (!availableWidth) {
            return available;
        }

        // this is all inner box nonsense....
        // SizeState paddingLeft = calculateSize(req.paddingLeft, req.available.width);
        // const auto* resolvedPaddingLeft = std::get_if<float>(&paddingLeft);

        // if (!resolvedPaddingLeft) {
        //     return paddingLeft;
        // }

        // SizeState paddingRight = calculateSize(req.paddingRight, req.available.width);
        // const auto* resolvedPaddingRight = std::get_if<float>(&paddingRight);

        // if (!resolvedPaddingRight) {
        //     return paddingRight;
        // }

        // SizeState borderWidth = calculateSize(req.borderWidth, req.available.width);
        // const auto* resolvedBorderWidth = std::get_if<float>(&borderWidth);

        // if (!resolvedBorderWidth) {
        //     return borderWidth;
        // }

        float automaticWidth = *availableWidth
            - req.margins.left
            - req.margins.right;

        if (outOfFlow && opposingInsets) {
            SizeState left = calculateSize(*req.left, req.available.width);
            const auto* resolvedLeft = std::get_if<float>(&left);

            if (!resolvedLeft) {
                return left;
            }

            SizeState right = calculateSize(*req.right, req.available.width);
            const auto* resolvedRight = std::get_if<float>(&right);

            if (!resolvedRight) {
                return right;
            }

            return automaticWidth - *resolvedLeft - *resolvedRight;
        }

        // otherwise: just stretch
        return automaticWidth;
    }

    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

auto resolvePadding(const SizeRequest& req) -> PaddingResult {
    SizeState top = calculateSize(req.paddingTop, req.available.width);
    SizeState right = calculateSize(req.paddingRight, req.available.width);
    SizeState bottom = calculateSize(req.paddingBottom, req.available.width);
    SizeState left = calculateSize(req.paddingLeft, req.available.width);

    const auto* resolvedTop = std::get_if<float>(&top);
    const auto* resolvedRight = std::get_if<float>(&right);
    const auto* resolvedBottom = std::get_if<float>(&bottom);
    const auto* resolvedLeft = std::get_if<float>(&left);

    return {
        .top = resolvedTop ? *resolvedTop : 0.0f,
        .right = resolvedRight ? *resolvedRight : 0.0f,
        .bottom = resolvedBottom ? *resolvedBottom : 0.0f,
        .left = resolvedLeft ? *resolvedLeft : 0.0f,
    };
}

auto resolveBorder(const SizeRequest& req) -> BorderResult {
    SizeState top = calculateSize(req.borderTop, req.available.width);
    SizeState right = calculateSize(req.borderRight, req.available.width);
    SizeState bottom = calculateSize(req.borderBottom, req.available.width);
    SizeState left = calculateSize(req.borderLeft, req.available.width);

    const auto* resolvedTop = std::get_if<float>(&top);
    const auto* resolvedRight = std::get_if<float>(&right);
    const auto* resolvedBottom = std::get_if<float>(&bottom);
    const auto* resolvedLeft = std::get_if<float>(&left);

    return {
        .top = resolvedTop ? *resolvedTop : 0.0f,
        .right = resolvedRight ? *resolvedRight : 0.0f,
        .bottom = resolvedBottom ? *resolvedBottom : 0.0f,
        .left = resolvedLeft ? *resolvedLeft : 0.0f,
    };
}

auto resolveInnerWidth(const SizeState& size, const PaddingResult& padding, const BorderResult& border) -> SizeState {
    const auto* resolvedPaddingLeft = std::get_if<float>(&padding.left);
    const auto* resolvedPaddingRight = std::get_if<float>(&padding.right);
    const auto* resolvedBorderLeft = std::get_if<float>(&border.left);
    const auto* resolvedBorderRight = std::get_if<float>(&border.right);

    // copy inner size & modify
    return std::visit(Overloaded{
        [&](float innerSize) -> SizeState {        
            if (resolvedPaddingLeft) {
                innerSize -= *resolvedPaddingLeft;
            }

            if (resolvedPaddingRight) {
                innerSize -= *resolvedPaddingRight;
            }

            if (resolvedBorderLeft) {
                innerSize -= *resolvedBorderLeft;
            }

            if (resolvedBorderRight) {
                innerSize -= *resolvedBorderRight;
            }

            return innerSize;
        },
        [&](auto& other) -> SizeState {
            return other;
        }
    }, size);
}

// KNOWN DIVERGENCE FROM BROWSERS: percentage heights against a content produced basis
//
// a percent height inside an auto height ancestor resolves here and does not in a browser.
// e.g. parent height auto, child height 50%: we give the child half the parent's content
// height, a browser gives the child its own content height (percent behaves as auto).
//
// why browsers do that: CSS2 10.5 says if the containing block's height is "not specified
// explicitly (i.e. it depends on content height)" the used height is calculated as if auto
// was specified. the condition is on the containing block's *specified* value, not on
// whether a number exists for it. so it does not matter that we have a perfectly good
// definite height by the second pass; the browser's resolution path never reads it. it
// reads style, and style still says auto.
//
// width has no counterpart rule. percent widths resolve against the used content width
// directly, which is why a percent width inside a shrink to fit float resolves against a
// content produced number without complaint. so it is a real axis asymmetry.
//
// why we do not encode it: there is no principle to derive it from. block layout has no
// modern spec at all - css-box-3 retired its block layout prose for a Block Layout module
// that was never written, and css-sizing-3 3.2 delegates percent resolution to "the
// relevant layout module", which for block layout is still CSS2 chapter 10. 10.5 was
// written to describe what implementations already did in 1998, and css-sizing-3 3.2.1
// retrofits a name onto it ("behaves as auto") while noting the language needs updating.
// encoding it means a special case in the sizing model to reproduce what is, in practice,
// a no-op that authors write freely because it does nothing.
//
// what this costs us: authors write percent heights under auto height ancestors expecting
// nothing to happen. here something happens. worth watching that it is stable and not just
// different - the parent's content height now depends on a child whose height depends on
// the parent, so check whether the pass count bounds it (parent 128 / child 64, stable but
// inconsistent) or whether it keeps collapsing. that is a property of the pass structure,
// not of this function.
auto resolveHeight(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.height);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);

    // return specified right away
    if (!error) {
        return resolved;
    }

    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicHeight(size, *intrinsic, req);
    }

    // if our resulting size is automatic
    if (*error == SizeError::Auto) {
        // then, branch from here
        // are we *out of flow* and do we have insets?
        bool outOfFlow = req.position == style::Position::Absolute || req.position == style::Position::Fixed;
        bool opposingInsets = req.top.has_value() && req.bottom.has_value();

        // are we content sizing?
        if (req.automaticHeight == AutomaticSizing::UseContent && !(outOfFlow && opposingInsets)) {
            if (!intrinsic || !std::holds_alternative<float>(intrinsic->maximum)) {
                return SizeError::ContentDependent;
            }
            
            return intrinsic->maximum;
        }

        // are we avail sizing?
        // first, refine the available size
        SizeState available = calculateSize(req.available.height, std::monostate{});
        const auto* availableHeight = std::get_if<float>(&available);

        if (!availableHeight) {
            return available;
        }

        float automaticHeight = *availableHeight
            - req.margins.top
            - req.margins.bottom;

        if (outOfFlow && opposingInsets) {
            SizeState top = calculateSize(*req.top, req.available.height);
            const auto* resolvedTop = std::get_if<float>(&top);

            if (!resolvedTop) {
                return top;
            }

            SizeState bottom = calculateSize(*req.bottom, req.available.height);
            const auto* resolvedBottom = std::get_if<float>(&bottom);

            if (!resolvedBottom) {
                return bottom;
            }

            return automaticHeight - *resolvedTop - *resolvedBottom;
        }

        // otherwise: just stretch
        return automaticHeight;
    }

    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

auto resolveInnerHeight(const SizeState& size, const PaddingResult& padding, const BorderResult& border) -> SizeState {
    const auto* resolvedPaddingTop = std::get_if<float>(&padding.top);
    const auto* resolvedPaddingBottom = std::get_if<float>(&padding.bottom);
    const auto* resolvedBorderTop = std::get_if<float>(&border.top);
    const auto* resolvedBorderBottom = std::get_if<float>(&border.bottom);

    // copy inner size & modify
    return std::visit(Overloaded{
        [&](float innerSize) -> SizeState {        
            if (resolvedPaddingTop) {
                innerSize -= *resolvedPaddingTop;
            }

            if (resolvedPaddingBottom) {
                innerSize -= *resolvedPaddingBottom;
            }

            if (resolvedBorderTop) {
                innerSize -= *resolvedBorderTop;
            }

            if (resolvedBorderBottom) {
                innerSize -= *resolvedBorderBottom;
            }

            return innerSize;
        },
        [&](auto& other) -> SizeState {
            return other;
        }
    }, size);
}

auto resolvePaddingBoxWidth(const SizeState& size, const BorderResult& border) -> SizeState {
    return std::visit(Overloaded{
        [&](float paddingBoxSize) -> SizeState {
            if (std::holds_alternative<float>(border.left)) {
                paddingBoxSize -= std::get<float>(border.left);
            }

            if (std::holds_alternative<float>(border.right)) {
                paddingBoxSize -= std::get<float>(border.right);
            }

            return paddingBoxSize;
        },
        [&](auto& other) -> SizeState {
            return other;
        }
    }, size);
}

auto resolvePaddingBoxHeight(const SizeState& size, const BorderResult& border) -> SizeState {
    return std::visit(Overloaded{
        [&](float paddingBoxSize) -> SizeState {
            if (std::holds_alternative<float>(border.top)) {
                paddingBoxSize -= std::get<float>(border.top);
            }

            if (std::holds_alternative<float>(border.bottom)) {
                paddingBoxSize -= std::get<float>(border.bottom);
            }

            return paddingBoxSize;
        },
        [&](auto& other) -> SizeState {
            return other;
        }
    }, size);
}

// these ONLY exist because of different auto behavior fo min/max width and height
auto resolveMinWidth(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.width);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);

    // return specified right away
    if (!error) {
        return resolved;
    }

    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicWidth(size, *intrinsic, req);
    }

    // if our resulting size is automatic (differs from above):
    if (*error == SizeError::Auto) {
        // usually, floor it to 0 (the automatic minimum)
        if (req.automaticMinimumWidth == AutomaticMinimum::Zero) {
            return 0.0f;
        }

        if (!intrinsic) {
            return SizeError::ContentDependent;
        }

        SizeState specified = calculateSize(req.specified.width, req.available.width);
        const auto* specifiedWidth = std::get_if<float>(&specified);
        const auto* contentMinimum = std::get_if<float>(&intrinsic->minimum);

        if (specifiedWidth && contentMinimum) {
            return std::min(*specifiedWidth, *contentMinimum);
        }

        return intrinsic->minimum;
    }

    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

auto resolveMaxWidth(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.width);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);

    // return specified right away
    if (!error) {
        return resolved;
    }

    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicWidth(size, *intrinsic, req);
    }

    // there is no automatic branch; i do not want to throw an error.
    //  maybe no-op this? Dont do anything?
    if (*error == SizeError::Auto) {
        return std::monostate{};
    }
    
    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

auto resolveMinHeight(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.height);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);

    // return specified right away
    if (!error) {
        return resolved;
    }

    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicHeight(size, *intrinsic, req);
    }

    // if our resulting size is automatic (differs from above):
    if (*error == SizeError::Auto) {
        // usually, floor it to 0 (the automatic minimum)
        if (req.automaticMinimumHeight == AutomaticMinimum::Zero) {
            return 0.0f;
        }

        if (!intrinsic) {
            return SizeError::ContentDependent;
        }

        SizeState specified = calculateSize(req.specified.height, req.available.height);
        const auto* specifiedHeight = std::get_if<float>(&specified);
        const auto* contentMinimum = std::get_if<float>(&intrinsic->minimum);

        if (specifiedHeight && contentMinimum) {
            return std::min(*specifiedHeight, *contentMinimum);
        }

        return intrinsic->minimum;
    }

    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

auto resolveMaxHeight(const SizeState& size, SizeRequest& req, const std::optional<IntrinsicResult>& intrinsic) -> SizeState  {
    // run size through a calculate size pass (maybe avail too)
    SizeState resolved = calculateSize(size, req.available.height);

    // if our resulting size is a float
    const auto* error = std::get_if<SizeError>(&resolved);

    // return specified right away
    if (!error) {
        return resolved;
    }

    if (*error == SizeError::ContentDependent) {
        if (!intrinsic) {
            return resolved;
        }

        return resolveIntrinsicHeight(size, *intrinsic, req);
    }

    // there is no automatic branch; i do not want to throw an error.
    //  maybe no-op this? Dont do anything?
    if (*error == SizeError::Auto) {
        return std::monostate{};
    }
    
    // should we just early return, or mutate a starting size?
    // not clear to me that mutation is necessarily good
    return resolved;
}

// handles intrinsic cases
// intrinsic width (min, max, fit content)
// intrinsic height (min, max, fit content)

// the anti revolves around these two ops
// intrinsic height given set width (previously resolved)
// unknown/skip: intrinsic width based on resolved height: unlikely / nonexistent
// to start, the anti wil be ignored for resolveIntrinsicWidth
// this should likely not return a size state, but probably a min and max size (intrinsic result type)
// IntrinsicResult? (intrinsic sizes as is is not satisfactory and relies on old Size, which is more of a description than a proper intermediate)

auto measureIntrinsicWidth(
    tree::RenderTree& tree,
    tree::TreeNode* node,
    const FrameInfo& frameInfo,
    const layout::Constraints& constraints,
    SizeRequest req
) -> IntrinsicResult {
    if (req.resolvingIntrinsicWidth || req.resolvingIntrinsicHeight) {
        return {
            .minimum = SizeError::ContentDependent,
            .maximum = SizeError::ContentDependent,
        };
    }

    // first; create a new request (or have the recursive tree func do this)
    // this new request should set resolvingIntrinsicWidth = true
    req.resolvingIntrinsicWidth = true;
    req.intrinsicWidthRequest = IntrinsicRequest::Both;

    // override.width may have been populated by an earlier pass from the node's
    // used layout width. Carrying that cached measurement into this new intrinsic
    // pass makes an automatic width resolve back to the previous used width, which
    // then gets reported and collected as the intrinsic width. Start without that
    // prior output so this pass measures the node's actual content.
    req.override.width = style::Size::autoSize();
    req.automaticWidth = AutomaticSizing::UseContent;
        
    /*
        BIG TODO: (not yet done, and kind of only semi-related to this function)
        create an abstraction to make the inline text breaking algorithm less dependent
        on the leakiness of size; maybe we should create a separate
        InlineContext? that the buildInlineBoxes take in
        and that is generated by a function here (ok this was kind of done alr)
    */

    // afterwards, establish the recursive call
    auto output = tree.layoutRecursive(node, frameInfo, std::move(constraints), false, std::move(req));
    auto intrinsic = output.intrinsicSizes;

    if (!intrinsic) {
        return {
            .minimum = SizeError::ContentDependent,
            .maximum = SizeError::ContentDependent,
        };
    }

    return {
        .minimum = intrinsic->minimum,
        .maximum = intrinsic->maximum
    };
}

auto measureIntrinsicHeight(
    tree::RenderTree& tree,
    tree::TreeNode* node,
    const FrameInfo& frameInfo,
    const layout::Constraints& constraints,
    const SizeState& antiSize,
    SizeRequest req
) -> IntrinsicResult {
    // antisize: USED HERE

    if (req.resolvingIntrinsicHeight || req.resolvingIntrinsicWidth) {
        return {
            .minimum = SizeError::ContentDependent,
            .maximum = SizeError::ContentDependent,
        };
    }

    // first; create a new request (or have the recursive tree func do this)
    // this new request should set resolvingIntrinsicHeight = true
    req.resolvingIntrinsicHeight = true;
    req.intrinsicHeightRequest = IntrinsicRequest::Both;
    
    // measured.explicitHeight = std::unexpected(style::SizeError::Auto);
    
    req.override.height = style::Size::autoSize();
    req.automaticHeight = AutomaticSizing::UseContent;

    // if an antiSize has been resolved and provided via antisize, the request SHOULD note this
    SizeState resolvedAntiSize = calculateSize(antiSize, req.available.width);
    const auto* resolvedWidth = std::get_if<float>(&resolvedAntiSize);

    if (resolvedWidth) {
        req.override.width = *resolvedWidth;
    }

    // establish the recursive call; make sure it establishes the specified antiSize correctly
    auto output = tree.layoutRecursive(node, frameInfo, std::move(constraints), false, std::move(req));
    auto intrinsic = output.intrinsicSizes;


    if (!intrinsic) {
        return {
            .minimum = SizeError::ContentDependent,
            .maximum = SizeError::ContentDependent,
        };
    }

    return {
        .minimum = intrinsic->minimum,
        .maximum = intrinsic->maximum
    };
}

// determine based on min/max/fit content and provided sizes
auto resolveIntrinsicWidth(const SizeState& size, const IntrinsicResult& intrinsic, SizeRequest& req) -> SizeState {
    // fairly simple
    // take the min and max, and according to the requested size:
        // request requires min
            // return min
        // request requires max
            // return max
        // request requires fit content
            // clampSize with min and max set

    /*
        Non-intrinsic values fall back to ordinary size calculation.
    */

    const auto* request = std::get_if<style::Size>(&size);

    if (!request) {
        return size;
    }

    switch (request->unit) {
        case style::Unit::MinContent:
            return intrinsic.minimum;
        case style::Unit::MaxContent:
            return intrinsic.maximum;
        case style::Unit::FitContent: {
            SizeState available = calculateSize(req.available.width, std::monostate{});
            return clampSize(available, intrinsic.minimum, intrinsic.maximum);
        }
        default:
            return calculateSize(size, req.available.width);
    }
}
auto resolveIntrinsicHeight(const SizeState& size, const IntrinsicResult& intrinsic, SizeRequest& req) -> SizeState {
    // fairly simple
    // take the min and max, and according to the requested size:
        // request requires min
            // return min
        // request requires max
            // return max
        // request requires fit content
            // clampSize with min and max set

    /*
        Non-intrinsic values fall back to ordinary size calculation.
    */

    const auto* request = std::get_if<style::Size>(&size);

    if (!request) {
        return size;
    }

    switch (request->unit) {
        case style::Unit::MinContent:
            return intrinsic.minimum;
        case style::Unit::MaxContent:
            return intrinsic.maximum;
        case style::Unit::FitContent: {
            SizeState available = calculateSize(req.available.height, std::monostate{});
            return clampSize(available, intrinsic.minimum, intrinsic.maximum);
        }
        default:
            return calculateSize(size, req.available.height);
    }
}


// clamp a size
// i went through two design ideas:
// clampSizeAgainstMin & clampSizeAgainstMax separation 
// i decided on a unified version, where you pass monostate if one does not exist
// this will probably end up in a few nested variants
// this may cause issues:
// issue 1: what if min > max? min wins
// issue 2: does this create an implied fit content operation? basically, if neither is monostate
auto clampSize(const SizeState& size, const SizeState& min, const SizeState& max) -> SizeState {
    // invariant: min/max have already been resolved
    // should we check that they have? Or is that a waste of time?
    // I lean towards the later

    // case 1: min and max defined
        // apply max
        // then apply min
        // return new size
    // case 2: min defined:
        // apply against min
        // return
    // case 3: max defined:
        // apply against max
        // return max
    // case 4: neither defined
        // to ensure case coverage
        // just no op and return exactly the asme thing
        // albeit i dont really like this because its wasted memory
        // allocating a new object

    const auto* resolvedSize = std::get_if<float>(&size);
    
    if (!resolvedSize) {
        return size;
    }

    float clamped = *resolvedSize;

    const auto* resolvedMax = std::get_if<float>(&max);
    if (resolvedMax) {
        clamped = std::min(clamped, *resolvedMax);
    }

    const auto* resolvedMin = std::get_if<float>(&min);
    if (resolvedMin) {
        clamped = std::max(clamped, *resolvedMin);
    }

    return clamped;
}

auto resolveContributionWidth(const layout::IntrinsicSizes& content, const SizeResult& sizeResult) -> layout::IntrinsicSizes {
    const auto* borderBoxWidth = std::get_if<float>(&sizeResult.borderBoxSize.width);

    if (borderBoxWidth) {
        return {.minimum = *borderBoxWidth, .maximum = *borderBoxWidth};
    }

    float minimumWidth = content.minimum;
    float maximumWidth = content.maximum;

    const auto* resolvedPaddingLeft = std::get_if<float>(&sizeResult.padding.left);
    const auto* resolvedPaddingRight = std::get_if<float>(&sizeResult.padding.right);
    const auto* resolvedBorderLeft = std::get_if<float>(&sizeResult.border.left);
    const auto* resolvedBorderRight = std::get_if<float>(&sizeResult.border.right);

    if (resolvedPaddingLeft) {
        minimumWidth += *resolvedPaddingLeft;
        maximumWidth += *resolvedPaddingLeft;
    }

    if (resolvedPaddingRight) {
        minimumWidth += *resolvedPaddingRight;
        maximumWidth += *resolvedPaddingRight;
    }

    if (resolvedBorderLeft) {
        minimumWidth += *resolvedBorderLeft;
        maximumWidth += *resolvedBorderLeft;
    }

    if (resolvedBorderRight) {
        minimumWidth += *resolvedBorderRight;
        maximumWidth += *resolvedBorderRight;
    }

    SizeState clampedMinimum = clampSize(minimumWidth, sizeResult.minimum.width, sizeResult.maximum.width);
    SizeState clampedMaximum = clampSize(maximumWidth, sizeResult.minimum.width, sizeResult.maximum.width);

    return {.minimum = std::get<float>(clampedMinimum), .maximum = std::get<float>(clampedMaximum)};
}

auto resolveContributionHeight(const layout::IntrinsicSizes& content, const SizeResult& sizeResult) -> layout::IntrinsicSizes {
    const auto* borderBoxHeight = std::get_if<float>(&sizeResult.borderBoxSize.height);

    if (borderBoxHeight) {
        return {.minimum = *borderBoxHeight, .maximum = *borderBoxHeight};
    }

    float minimumHeight = content.minimum;
    float maximumHeight = content.maximum;

    const auto* resolvedPaddingTop = std::get_if<float>(&sizeResult.padding.top);
    const auto* resolvedPaddingBottom = std::get_if<float>(&sizeResult.padding.bottom);
    const auto* resolvedBorderTop = std::get_if<float>(&sizeResult.border.top);
    const auto* resolvedBorderBottom = std::get_if<float>(&sizeResult.border.bottom);

    if (resolvedPaddingTop) {
        minimumHeight += *resolvedPaddingTop;
        maximumHeight += *resolvedPaddingTop;
    }

    if (resolvedPaddingBottom) {
        minimumHeight += *resolvedPaddingBottom;
        maximumHeight += *resolvedPaddingBottom;
    }

    if (resolvedBorderTop) {
        minimumHeight += *resolvedBorderTop;
        maximumHeight += *resolvedBorderTop;
    }

    if (resolvedBorderBottom) {
        minimumHeight += *resolvedBorderBottom;
        maximumHeight += *resolvedBorderBottom;
    }

    SizeState clampedMinimum = clampSize(minimumHeight, sizeResult.minimum.height, sizeResult.maximum.height);
    SizeState clampedMaximum = clampSize(maximumHeight, sizeResult.minimum.height, sizeResult.maximum.height);

    return {.minimum = std::get<float>(clampedMinimum), .maximum = std::get<float>(clampedMaximum)};
}

// this will also probably end up as a massive function switching between possibilites
// no height, no width
// height, no width
// width, no height
// height, width
auto transferAspectRatio(const SizePair& pair, float ratio) -> SizePair {
    // first: check ratio
    // if less than or equal to 0.0, return the existing size pair
    // that being said, this is overly defensive and just should not happen
    if (ratio <= 0.0f) {
        return pair;
    }

    // case 1: width and height
        // return same size pair
    // case 2: width, no height
        // transfer width onto height via ratio
    // case 3: no widht, height:
        // transfer height onto width via ratio
    // case 4: no width and no height
        // no op, return same size pair

    const auto* width = std::get_if<float>(&pair.width);
    const auto* height = std::get_if<float>(&pair.height);

    SizePair result = pair;

    if (width && !height) {
        result.height = *width / ratio;
    } else if (height && !width) {
        result.width = *height * ratio;
    }

    return result;
}




auto evaluateSize(
    tree::RenderTree& tree,
    tree::TreeNode* node,
    const FrameInfo& frameInfo,
    const layout::Constraints& constraints,
    SizeRequest req,
    std::optional<std::unordered_map<size_t, SizeResult>&> sizeCache
) -> SizeResult
{
    /*
        flow of func:
        
        resolve preferred width and height
        resolve width/height minimums and maximums

        if width was requested as auto, remains unresolved, and height is numeric:
            transfer height into width

        if preferred/minimum/maximum width needs intrinsic facts:
            measure intrinsic width
            rerun only the width operations that needed those facts

        clamp width

        if height was requested as auto, remains unresolved, and width is numeric:
            transfer width into height

        if preferred/minimum/maximum height needs intrinsic facts:
            measure intrinsic height using the clamped width
            rerun only the height operations that needed those facts

        clamp height
        return the partial or complete result  
    */

    size_t sizeKey = 0;
    hash_combine(sizeKey, node);
    sizeKey = hashSizeRequest(req, sizeKey);

    if (sizeCache) {
        auto it = sizeCache->find(sizeKey);
        if (it != sizeCache->end()) {
            return it->second;
        }
    }

    const auto& requestedWidth = std::holds_alternative<std::monostate>(req.override.width)
        ? req.specified.width
        : req.override.width;
    const auto& requestedHeight = std::holds_alternative<std::monostate>(req.override.height)
        ? req.specified.height
        : req.override.height;

    const auto* requestedWidthSize = std::get_if<style::Size>(&requestedWidth);
    const auto* requestedHeightSize = std::get_if<style::Size>(&requestedHeight);
    const auto* requestedWidthError = std::get_if<SizeError>(&requestedWidth);
    const auto* requestedHeightError = std::get_if<SizeError>(&requestedHeight);

    bool automaticWidth = (requestedWidthSize && requestedWidthSize->isAuto()) || (requestedWidthError && *requestedWidthError == SizeError::Auto);
    bool automaticHeight = (requestedHeightSize && requestedHeightSize->isAuto()) || (requestedHeightError && *requestedHeightError == SizeError::Auto);

    PaddingResult padding = resolvePadding(req);
    BorderResult border = resolveBorder(req);

    SizePair size {
        .width = resolveWidth(requestedWidth, req, std::nullopt),
        .height = resolveHeight(requestedHeight, req, std::nullopt),
    };

    // if (node->id == 4) {
    //     std::println("size resolver, req: {}, resolved: {}", describeSizeState(requestedWidth), describeSizeState(size.width));
    // }

    SizePair minimum {
        .width = resolveMinWidth(req.minimum.width, req, std::nullopt),
        .height = resolveMinHeight(req.minimum.height, req, std::nullopt),
    };

    SizePair maximum {
        .width = resolveMaxWidth(req.maximum.width, req, std::nullopt),
        .height = resolveMaxHeight(req.maximum.height, req, std::nullopt),
    };

    const auto* widthError = std::get_if<SizeError>(&size.width);
    const auto* minWidthError = std::get_if<SizeError>(&minimum.width);
    const auto* maxWidthError = std::get_if<SizeError>(&maximum.width);
    const auto* heightError = std::get_if<SizeError>(&size.height);
    const auto* minHeightError = std::get_if<SizeError>(&minimum.height);
    const auto* maxHeightError = std::get_if<SizeError>(&maximum.height);

    // if (node->id == 4) {
    //     std::println("blue - is this class of auto error... true? {}", widthError && *widthError == SizeError::ContentDependent);
    // }
    bool widthIntrinsicError = widthError && *widthError == SizeError::ContentDependent;
    bool minWidthIntrinsicError = (minWidthError && *minWidthError == SizeError::ContentDependent)
                                || req.intrinsicWidthRequest == IntrinsicRequest::Minimum
                                || req.intrinsicWidthRequest == IntrinsicRequest::Both;
    bool maxWidthIntrinsicError = (maxWidthError && *maxWidthError == SizeError::ContentDependent)
                                || req.intrinsicWidthRequest == IntrinsicRequest::Maximum
                                || req.intrinsicWidthRequest == IntrinsicRequest::Both;
                                
    bool heightIntrinsicError = heightError && *heightError == SizeError::ContentDependent;
    bool minHeightIntrinsicError = (minHeightError && *minHeightError == SizeError::ContentDependent)
                                    || req.intrinsicHeightRequest == IntrinsicRequest::Minimum
                                    || req.intrinsicHeightRequest == IntrinsicRequest::Both;
    bool maxHeightIntrinsicError = (maxHeightError && *maxHeightError == SizeError::ContentDependent)
                                    || req.intrinsicHeightRequest == IntrinsicRequest::Maximum
                                    || req.intrinsicHeightRequest == IntrinsicRequest::Both;

    bool measureWidthIntrinsics = req.intrinsicWidthRequest != IntrinsicRequest::None;
    bool measureHeightIntrinsics = req.intrinsicHeightRequest != IntrinsicRequest::None;

    bool widthFromAspectRatio = false;

    if (req.aspectRatio && automaticWidth && !std::holds_alternative<float>(size.width) && std::holds_alternative<float>(size.height)) {
        SizePair transferred = transferAspectRatio(size, *req.aspectRatio);
        size.width = transferred.width;
        widthFromAspectRatio = true;
    }

    std::optional<IntrinsicResult> widthIntrinsic;

    // how do I measure both sizing modes?
    if (measureWidthIntrinsics && (widthIntrinsicError || minWidthIntrinsicError || maxWidthIntrinsicError)) {
        widthIntrinsic = measureIntrinsicWidth(tree, node, frameInfo, constraints, req);

        if (widthIntrinsicError && !widthFromAspectRatio) {
            size.width = resolveWidth(requestedWidth, req, widthIntrinsic);
        }
        if (minWidthIntrinsicError) {
            minimum.width = resolveMinWidth(req.minimum.width, req, widthIntrinsic);
        }
        if (maxWidthIntrinsicError) {
            maximum.width = resolveMaxWidth(req.maximum.width, req, widthIntrinsic);
        }
    }

    // prevent a width request from carrying over for the intrinsic height pass (nullopt =/= None)
    // which overwrites the resolvingIntrinsicWidth flag
    req.intrinsicWidthRequest = IntrinsicRequest::None;

    size.width = clampSize(size.width, minimum.width, maximum.width);

    bool heightFromAspectRatio = false;

    if (req.aspectRatio && automaticHeight && !std::holds_alternative<float>(size.height) && std::holds_alternative<float>(size.width)) {
        SizePair transferred = transferAspectRatio(size, *req.aspectRatio);
        size.height = transferred.height;
        heightFromAspectRatio = true;
    }

    std::optional<IntrinsicResult> heightIntrinsic;

    if (measureHeightIntrinsics && (heightIntrinsicError || minHeightIntrinsicError || maxHeightIntrinsicError)) {
        heightIntrinsic = measureIntrinsicHeight(tree, node, frameInfo, constraints, size.width, req);

        if (heightIntrinsicError && !heightFromAspectRatio) {
            size.height = resolveHeight(requestedHeight, req, heightIntrinsic);
        }
        if (minHeightIntrinsicError) {
            minimum.height = resolveMinHeight(req.minimum.height, req, heightIntrinsic);
        }
        if (maxHeightIntrinsicError) {
            maximum.height = resolveMaxHeight(req.maximum.height, req, heightIntrinsic);
        }
    }

    req.intrinsicHeightRequest = std::nullopt;

    size.height = clampSize(size.height, minimum.height, maximum.height);

    SizePair paddingBoxSize {
        .width = resolvePaddingBoxWidth(size.width, border),
        .height = resolvePaddingBoxHeight(size.height, border)
    };

    // inner sizes
    SizePair innerSize {
        .width = resolveInnerWidth(size.width, padding, border),
        .height = resolveInnerHeight(size.height, padding, border)
    };

    SizeResult result = {
        .borderBoxSize = size,
        .paddingBoxSize = paddingBoxSize,
        .innerSize = innerSize,
        .minimum = minimum,
        .maximum = maximum,
        .padding = padding,
        .border = border,
        .widthIntrinsicSizes = widthIntrinsic,
        .heightIntrinsicSizes = heightIntrinsic,
    };

    if (sizeCache) {
        sizeCache->insert({sizeKey, result});
    }

    return result;
}

// next targets
// SPEED (probably last; memoize better?)
// normal flow (fairly easy?)
// grid (fairly easy i think now that we have a good flex base and can model grid's refactor after it)
