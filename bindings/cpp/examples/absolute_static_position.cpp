#include <butterfly.hpp>
#include <string>

void index() {
    using gui::div;
    using gui::span;
    using gui::text;
    using S = gui::Size;
    using gui::AlignItems;
    using gui::AlignSelf;
    using gui::Display;
    using gui::FlexDirection;
    using gui::FlexWrap;
    using gui::JustifyContent;
    using gui::JustifyItems;
    using gui::JustifySelf;
    using gui::Overflow;
    using gui::Position;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";

    const simd_float4 background{0.06, 0.07, 0.09, 1.0};
    const simd_float4 boxColor{0.15, 0.16, 0.20, 1.0};
    const simd_float4 wrapperColor{0.22, 0.24, 0.30, 1.0};
    const simd_float4 labelColor{0.70, 0.73, 0.80, 1.0};
    const simd_float4 textColor{0.96, 0.97, 1.0, 1.0};
    const simd_float4 cyan{0.08, 0.72, 0.86, 1.0};
    const simd_float4 pink{0.96, 0.30, 0.46, 1.0};
    const simd_float4 yellow{0.98, 0.76, 0.20, 1.0};

    auto box = [&]() {
        return div(S::px(200), S::px(110), boxColor)
            .position(Position::Relative)
            .padding(S::px(16))
            .font(Arial)
            .fontSize(S::pt(12))
            .color(textColor);
    };

    auto wrapper = [&]() {
        return div().backgroundColor(wrapperColor).padding(S::px(10));
    };

    auto flow = [&](float height = 30) {
        return div(S::px(60), S::px(height), cyan);
    };

    auto probe = [&](Position position = Position::Absolute) {
        return div(S::px(40), S::px(24), pink).position(position);
    };

    auto inlineProbe = [&]() {
        return span().backgroundColor(pink).position(Position::Absolute)(text("abs"));
    };

    // Ring around the expected 40x24 probe, placed with explicit insets.
    auto expected = [&](float x, float y) {
        return div()
            .width(S::px(46))
            .height(S::px(30))
            .position(Position::Absolute)
            .left(S::px(x - 3))
            .top(S::px(y - 3))
            .borderWidth(S::px(2))
            .borderColor(yellow)
        ();
    };

    auto cell = [&](const std::string& title, auto&& subject) {
        return div()
            .display(Display::Flex)
            .flexDirection(FlexDirection::Col)
            .flexGap(S::px(6))
        (
            span().font(Arial).fontSize(S::pt(9)).color(labelColor)(text(title)),
            subject
        );
    };

    div(S::percent(1.0), S::percent(1.0), background)
        .display(Display::Flex)
        .flexWrap(FlexWrap::Wrap)
        .alignItems(AlignItems::FlexStart)
        .overflow(Overflow::Scroll)
        .padding(S::px(24))
        .flexGap(S::px(14))
    (
        cell("block: only child", box()(
            probe()(), expected(16, 16)
        )),
        cell("block: after a sibling", box()(
            flow()(), probe()(), expected(16, 46)
        )),
        cell("block: sibling mb 12 + own mt 10", box()(
            flow().marginBottom(S::px(12))(), probe().marginTop(S::px(10))(), expected(16, 68)
        )),
        cell("block: two static wrappers", box()(
            wrapper()(wrapper()(flow()(), probe()())), expected(36, 66)
        )),
        cell("block: absolute adds no height", box()(
            flow()(), probe()(), flow(20).marginLeft(S::px(60))(), expected(16, 46)
        )),

        cell("one axis: left 100", box()(
            flow()(), probe().left(S::px(100))(), expected(100, 46)
        )),
        cell("one axis: right 0", box()(
            flow()(), probe().right(S::px(0))(), expected(160, 46)
        )),
        cell("one axis: top 4, in wrapper", box()(
            wrapper()(flow()(), probe().top(S::px(4))()), expected(26, 4)
        )),
        cell("one axis: bottom 0, in wrapper", box()(
            wrapper()(flow()(), probe().bottom(S::px(0))()), expected(26, 86)
        )),
        cell("flex item: static, centered", box().display(Display::Flex).justifyContent(JustifyContent::Center).alignItems(AlignItems::Center)(
            wrapper().width(S::px(100)).height(S::px(60))(flow(20)(), probe()()), expected(60, 55)
        )),

        cell("flex: center / center", box().display(Display::Flex).justifyContent(JustifyContent::Center).alignItems(AlignItems::Center)(
            flow()(), probe()(), expected(80, 43)
        )),
        cell("flex: end / end", box().display(Display::Flex).justifyContent(JustifyContent::FlexEnd).alignItems(AlignItems::FlexEnd)(
            flow()(), probe()(), expected(144, 70)
        )),
        cell("flex col: center / end", box().display(Display::Flex).flexDirection(FlexDirection::Col).justifyContent(JustifyContent::Center).alignItems(AlignItems::FlexEnd)(
            flow()(), probe()(), expected(144, 43)
        )),
        cell("flex: space-between", box().display(Display::Flex).justifyContent(JustifyContent::SpaceBetween)(
            flow()(), flow()(), probe()(), expected(16, 16)
        )),
        cell("flex: align-self center", box().display(Display::Flex).alignItems(AlignItems::FlexStart)(
            flow()(), probe().alignSelf(AlignSelf::Center)(), expected(16, 43)
        )),

        cell("grid: default", box().display(Display::Grid).gridTemplateColumns({S::fr(1.0), S::fr(1.0)})(
            flow()(), probe()(), expected(16, 16)
        )),
        cell("grid: center / center", box().display(Display::Grid).gridTemplateColumns({S::fr(1.0), S::fr(1.0)}).justifyItems(JustifyItems::Center).alignItems(AlignItems::Center)(
            flow()(), probe()(), expected(80, 43)
        )),
        cell("grid: self end / end", box().display(Display::Grid).gridTemplateColumns({S::fr(1.0), S::fr(1.0)})(
            flow()(), probe().justifySelf(JustifySelf::End).alignSelf(AlignSelf::FlexEnd)(), expected(144, 70)
        )),
        cell("fixed: after a sibling", box()(
            flow()(), probe(Position::Fixed)(), expected(16, 46)
        )),
        cell("fixed: relative wrappers", box()(
            wrapper().position(Position::Relative)(
                wrapper().position(Position::Relative)(flow()(), probe(Position::Fixed)())
            ),
            expected(36, 66)
        )),

        cell("fixed: flex end / end", box().display(Display::Flex).justifyContent(JustifyContent::FlexEnd).alignItems(AlignItems::FlexEnd)(
            flow()(), probe(Position::Fixed)(), expected(144, 70)
        )),
        cell("inline: span right after text", box()(
            text("some text "), inlineProbe()
        )),
        cell("inline: span after wrapped text", box()(
            text("some longer text that wraps onto a second line "), inlineProbe()
        )),
        cell("inline: div goes below the text", box()(
            text("some text "), probe()()
        )),
        cell("inline: nested in a span", box()(
            text("some "), span()(text("nested "), inlineProbe())
        ))
    );
}

int main() {
    butterfly::run(index);
}
