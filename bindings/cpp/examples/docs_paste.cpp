#include <butterfly.hpp>
#include <string>

void index() {
    using gui::div;
    using gui::span;
    using gui::text;
    using S = gui::Size;
    using gui::Display;
    using gui::AlignItems;
    using gui::Overflow;
    using gui::WhiteSpace;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";

    const simd_float4 ink{0.96, 0.97, 1.0, 1.0};
    const simd_float4 dark{0.078, 0.090, 0.110, 1.0};
    const simd_float4 panel{0.15, 0.16, 0.20, 1.0};
    const simd_float4 yellow{0.98, 0.76, 0.20, 1.0};
    const simd_float4 blue{0.45, 0.80, 0.98, 1.0};
    const simd_float4 pink{0.96, 0.30, 0.46, 1.0};
    const simd_float4 green{0.38, 0.92, 0.56, 1.0};
    const simd_float4 purple{0.64, 0.42, 0.96, 1.0};
    const simd_float4 cyan{0.08, 0.72, 0.86, 1.0};

    auto edge = [&](simd_float4 border, float padding) {
        return span()
            .paddingLeft(S::px(padding))
            .paddingRight(S::px(padding))
            .borderColor(border)
            .borderWidth(S::px(2));
    };

    auto block = [&]() {
        return div()
            .backgroundColor(cyan)
            .color(dark);
    };

    div(S::percent(1.0), S::percent(1.0), simd_float4{0.06, 0.07, 0.09, 1.0})
        .display(Display::Flex)
        .alignItems(AlignItems::FlexStart)
        .padding(S::px(24))
        .overflow(Overflow::Scroll)
    (
        div(S::px(420), S::autoSize(), panel)
            .font(Arial)
            .fontSize(S::pt(16))
            .color(ink)
        (
            edge(pink, 6)
            (
                block()(text("Heading paragraph")),
                text("lead text "),
                edge(yellow, 4)
                (
                    text("link start"),
                    block()
                    (
                        text("card title "),
                        edge(green, 3)
                        (
                            text("new"),
                            block()(text("deep block")),
                            block(),
                            text("tail")
                        )
                    ),
                    block().display(Display::None)(text("hidden")),
                    text("link end")
                ),
                block()(block()(block()(text("nested blocks, no inline between")))),
                edge(blue, 4)(block()(text("only a block"))),
                span()
                    .whiteSpace(WhiteSpace::NoWrap)
                (
                    text("between blocks, must not wrap at all here")
                ),
                block()(text("list item 1")),
                block()
                (
                    text("list item 2 "),
                    edge(purple, 0)(block()(text("block inside item")))
                )
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
