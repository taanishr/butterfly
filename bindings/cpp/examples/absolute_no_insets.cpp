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
    using gui::Position;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";

    const simd_float4 labelColor{0.70, 0.73, 0.80, 1.0};
    const simd_float4 rowColor{0.15, 0.16, 0.20, 1.0};
    const simd_float4 textColor{0.96, 0.97, 1.0, 1.0};
    const simd_float4 pink{0.96, 0.30, 0.46, 1.0};

    auto label = [&](const std::string& value) {
        return span().font(Arial).fontSize(S::pt(12)).color(labelColor)(text(value));
    };

    auto row = [&]() {
        return div(S::px(360), S::autoSize(), rowColor)
            .position(Position::Relative)
            .padding(S::px(40))
            .font(Arial)
            .fontSize(S::pt(14))
            .color(textColor);
    };

    div(S::percent(1.0), S::percent(1.0), simd_float4{0.06, 0.07, 0.09, 1.0})
        .display(Display::Flex)
        .flexDirection(FlexDirection::Col)
        .alignItems(AlignItems::FlexStart)
        .padding(S::px(48))
        .flexGap(S::px(12))
    (
        label("ABSOLUTE, NO INSETS — \"hi\" RIGHT AFTER \"hello\""),
        row()(
            text("hello "),
            span().backgroundColor(pink).position(Position::Absolute)(text("hi"))
        ),

        label("ABSOLUTE, LEFT 0 TOP 0 — \"hi\" IN THE TOP LEFT CORNER"),
        row()(
            text("hello "),
            span().backgroundColor(pink).position(Position::Absolute).left(S::px(0)).top(S::px(0))(text("hi"))
        )
    );
}

int main() {
    butterfly::run(index);
}
