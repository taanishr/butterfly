#include <butterfly.hpp>
#include <string>

// Two text nodes in one paragraph. The button toggles only the first one: "abc " <-> Hebrew.
// With Hebrew, "123" must be drawn to its LEFT, so rows 1 and 2 should match row 3.
// Browser reference: tests/layout/web/src/app/bidi-sibling
void index() {
    using gui::div;
    using gui::text;
    using S = gui::Size;
    using gui::AlignItems;
    using gui::Display;
    using gui::Event;
    using gui::EventType;
    using gui::FlexDirection;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";
    const std::string hebrew = "אבג ";
    const simd_float4 panel{0.15, 0.16, 0.20, 1.0};
    const simd_float4 yellow{0.98, 0.76, 0.20, 1.0};

    auto row = [&]() {
        return div(S::px(300), S::autoSize(), panel).font(Arial).fontSize(S::pt(32));
    };
    auto label = [&](const std::string& value) {
        return div().font(Arial).fontSize(S::pt(12))(text(value));
    };

    auto plain = text("abc ");
    auto colored = text("abc ");

    auto button = div()
        .backgroundColor(simd_float4{0.20, 0.45, 0.95, 1.0})
        .padding(S::px(12))
        .font(Arial)
        .fontSize(S::pt(16))
        .addEventListener(EventType::MouseDown, [=, isHebrew = false](auto&, Event&) mutable {
            isHebrew = !isHebrew;
            plain.text(isHebrew ? hebrew : "abc ");
            colored.text(isHebrew ? hebrew : "abc ");
        })(text("Toggle Hebrew"));

    div(S::percent(1.0), S::percent(1.0), simd_float4{0.06, 0.07, 0.09, 1.0})
        .display(Display::Flex)
        .flexDirection(FlexDirection::Col)
        .alignItems(AlignItems::FlexStart)
        .padding(S::px(48))
        .flexGap(S::px(12))
    (
        button,
        label("1. EDITED, DEFAULT COLOR"),
        row()(plain, text("123")),
        label("2. EDITED, INHERITED YELLOW"),
        row().color(yellow)(colored, text("123")),
        label("3. REFERENCE: HEBREW FROM THE START"),
        row()(text(hebrew), text("123"))
    );
}

int main() {
    butterfly::run(index);
}
