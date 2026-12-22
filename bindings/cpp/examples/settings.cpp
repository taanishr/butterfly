#include <butterfly.hpp>
#include <string>

void index() {
    using gui::div;
    using gui::span;
    using gui::text;
    using S = gui::Size;
    using gui::Display;
    using gui::FlexDirection;
    using gui::AlignItems;
    using gui::JustifyContent;
    using gui::Overflow;
    using gui::PointerEvents;
    using gui::WhiteSpace;
    using gui::Easing;
    using gui::Event;
    using gui::EventType;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";
    const std::string ArialBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";

    constexpr auto rgb = [](int r, int g, int b, float a = 1.0f) {
        return simd_float4{r / 255.0f, g / 255.0f, b / 255.0f, a};
    };

    const auto background  = rgb(15, 17, 21);
    const auto surface     = rgb(24, 27, 33);
    const auto raised      = rgb(36, 40, 49);
    const auto rule        = rgb(48, 53, 63);
    const auto ink         = rgb(236, 238, 242);
    const auto muted       = rgb(139, 146, 158);
    const auto accent      = rgb(88, 101, 242);
    const auto accentHover = rgb(118, 130, 255);
    const auto green       = rgb(46, 196, 128);
    const auto off         = rgb(72, 78, 90);
    const auto notice      = rgb(40, 52, 92);
    const auto clear       = rgb(0, 0, 0, 0.0f);

    auto navItem = [&](const std::string& label, bool active) {
        const auto rest = active ? raised : clear;

        return div(S::percent(1.0), S::px(36), rest)
            .cornerRadius(S::px(8))
            .paddingLeft(S::px(12))
            .display(Display::Flex).alignItems(AlignItems::Center)
            .addEventListener(EventType::MouseEnter, [raised](auto& node, Event&) {
                node.animateBackgroundColor(raised, 0.12);
            })
            .addEventListener(EventType::MouseLeave, [rest](auto& node, Event&) {
                node.animateBackgroundColor(rest, 0.2);
            })
        (
            span().font(Arial).fontSize(S::pt(12)).color(active ? ink : muted)
                .whiteSpace(WhiteSpace::NoWrap)
                .pointerEvents(PointerEvents::None)(text(label))
        );
    };

    auto toggle = [&](const std::string& label, const std::string& detail, bool on) {
        auto knob = div(S::px(20), S::px(20), ink)
            .cornerRadius(S::px(10))
            .translate(simd_float2{on ? 20.0f : 0.0f, 0.0f})
            .pointerEvents(PointerEvents::None);

        return div()
            .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::SpaceBetween)
            .paddingTop(S::px(14)).paddingBottom(S::px(14))
        (
            div().display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(4))(
                span().font(ArialBold).fontSize(S::pt(13)).color(ink)(text(label)),
                span().font(Arial).fontSize(S::pt(11)).color(muted)(text(detail))
            ),
            div(S::px(44), S::px(24), on ? green : off)
                .cornerRadius(S::px(12))
                .padding(S::px(2))
                .flexShrink(S::px(0))
                .addEventListener(EventType::MouseDown, [knob, green, off](auto& track, Event&) mutable {
                    bool isOn = knob.translate().value_or(simd_float2{0.0f, 0.0f}).x > 0.0f;
                    knob.animateTranslate(simd_float2{isOn ? 0.0f : 20.0f, 0.0f}, 0.18, Easing::EaseOutQuad);
                    track.animateBackgroundColor(isOn ? off : green, 0.18);
                })
            (
                knob
            )
        );
    };

    auto button = [&](const std::string& label, simd_float4 rest, simd_float4 hover) {
        return div(S::px(136), S::px(38), rest)
            .cornerRadius(S::px(8))
            .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::Center)
            .addEventListener(EventType::MouseEnter, [hover](auto& node, Event&) {
                node.animateBackgroundColor(hover, 0.15);
            })
            .addEventListener(EventType::MouseLeave, [rest](auto& node, Event&) {
                node.animateBackgroundColor(rest, 0.2);
            })
        (
            span().font(ArialBold).fontSize(S::pt(12)).color(ink).pointerEvents(PointerEvents::None)(text(label))
        );
    };

    auto collapse = div(S::px(32), S::px(32), raised)
        .cornerRadius(S::px(8))
        .flexShrink(S::px(0))
        .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::Center)
    (
        span().font(ArialBold).fontSize(S::pt(14)).color(ink).pointerEvents(PointerEvents::None)(text("≡"))
    );

    auto sidebar = div(S::px(232), S::autoSize(), surface)
        .flexShrink(S::px(0))
        .overflow(Overflow::Hidden)
        .borderColor(rule).borderRightWidth(S::px(1))
        .padding(S::px(16))
        .display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(4))
    (
        div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(12)).marginBottom(S::px(16))(
            collapse,
            span().font(ArialBold).fontSize(S::pt(15)).color(ink).whiteSpace(WhiteSpace::NoWrap)(text("butterfly"))
        ),
        navItem("General", false),
        navItem("Appearance", true),
        navItem("Rendering", false),
        navItem("Shortcuts", false),
        navItem("About", false)
    );

    collapse.addEventListener(EventType::MouseDown, [sidebar](auto&, Event&) mutable {
        bool expanded = sidebar.width()->value > 72.0f;
        sidebar.animateWidth(S::px(expanded ? 64.0f : 232.0f), 0.28, Easing::EaseInOutQuad);
    });

    auto banner = div(S::percent(1.0), S::px(44), notice)
        .cornerRadius(S::px(8))
        .overflow(Overflow::Hidden)
        .paddingLeft(S::px(16))
        .flexShrink(S::px(0))
        .display(Display::Flex).alignItems(AlignItems::Center)
    (
        span().font(Arial).fontSize(S::pt(12)).color(ink)
            .whiteSpace(WhiteSpace::NoWrap)
            .pointerEvents(PointerEvents::None)(text("Changes are saved automatically. Click to dismiss."))
    );

    banner.addEventListener(EventType::MouseDown, [](auto& node, Event&) {
        node.animateOpacity(0.0f, 0.2)
            .animateHeight(S::px(0.0f), 0.3, Easing::EaseInOutQuad);
    });

    auto details = div(S::percent(1.0), S::px(0), clear)
        .overflow(Overflow::Hidden)
        .flexShrink(S::px(0))
        .display(Display::Flex).flexDirection(FlexDirection::Col)
    (
        toggle("Hardware acceleration", "Composite layers and text on the GPU", true),
        toggle("Phase overlay", "Draw per-phase timings over the window", false)
    );

    auto advancedHeader = div()
        .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::SpaceBetween)
        .paddingTop(S::px(14)).paddingBottom(S::px(14))
    (
        span().font(ArialBold).fontSize(S::pt(13)).color(ink).pointerEvents(PointerEvents::None)(text("Advanced")),
        span().font(Arial).fontSize(S::pt(11)).color(muted).pointerEvents(PointerEvents::None)(text("show / hide"))
    );

    advancedHeader.addEventListener(EventType::MouseDown, [details](auto&, Event&) mutable {
        bool open = details.height()->value > 0.0f;
        details.animateHeight(S::px(open ? 0.0f : 136.0f), 0.3, Easing::EaseInOutQuad);
    });

    div(S::percent(1.0), S::percent(1.0), background)
        .display(Display::Flex)
    (
        sidebar,
        div()
            .flexGrow(S::px(1))
            .padding(S::px(40))
            .display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(20))
        (
            div().display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(6))(
                span().font(ArialBold).fontSize(S::pt(24)).color(ink)(text("Appearance")),
                span().font(Arial).fontSize(S::pt(13)).color(muted)(text("Tune how the window looks and renders."))
            ),

            banner,

            div(S::percent(1.0), S::autoSize(), surface)
                .cornerRadius(S::px(12))
                .borderColor(rule).borderWidth(S::px(1))
                .paddingLeft(S::px(20)).paddingRight(S::px(20))
                .display(Display::Flex).flexDirection(FlexDirection::Col)
            (
                toggle("Dark mode", "Use the dark color scheme everywhere", true),
                toggle("Reduce motion", "Shorten or skip interface animations", false),
                toggle("Show scrollbars", "Always show scrollbars in scroll views", false)
            ),

            div(S::percent(1.0), S::autoSize(), surface)
                .cornerRadius(S::px(12))
                .borderColor(rule).borderWidth(S::px(1))
                .paddingLeft(S::px(20)).paddingRight(S::px(20))
                .display(Display::Flex).flexDirection(FlexDirection::Col)
            (
                advancedHeader,
                details
            ),

            div().display(Display::Flex).flexGap(S::px(12))(
                button("Save changes", accent, accentHover),
                button("Cancel", raised, rule)
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
