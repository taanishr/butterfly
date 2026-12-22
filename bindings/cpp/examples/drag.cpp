#include <butterfly.hpp>
#include <format>
#include <memory>

void index() {
    using gui::div;
    using gui::Event;
    using gui::EventType;
    using S = gui::Size;

    const simd_float2 area{400, 300};
    const simd_float2 size{136, 76};
    const auto travel = area - size;
    struct Drag {
        simd_float2 position;
        simd_float2 grab;
    };
    auto drag = std::make_shared<Drag>(travel / 2, simd_float2{});
    auto coordinates = [](simd_float2 p) {
        return std::format("x {:.0f}   y {:.0f}", float(p.x), float(p.y));
    };
    auto label = gui::text(coordinates(drag->position));

    auto tile = div(S::px(size.x), S::px(size.y), simd_float4{0.44f, 0.91f, 0.80f, 1})
        .cornerRadius(S::px(14))
        .display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col)
        .alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::Center)
        .flexGap(S::px(4))
        .translate(drag->position)
        .addEventListener(EventType::MouseDown, [drag](auto&, Event& event) {
            drag->grab = event.get<EventType::MouseDown>().position - drag->position;
        })
        .addEventListener(EventType::MouseDrag, [drag, travel, label, coordinates](auto& node, Event& event) mutable {
            const auto position = event.get<EventType::MouseDrag>().position - drag->grab;
            drag->position = simd_clamp(position, simd_float2{}, travel);
            node.translate(drag->position);
            label.text(coordinates(drag->position));
        })
    (
        gui::span().font("/System/Library/Fonts/Supplemental/Arial Bold.ttf")
            .fontSize(S::pt(14)).color(simd_float4{0.04f, 0.15f, 0.18f, 1})(gui::text("Drag me")),
        gui::span().font("/System/Library/Fonts/Supplemental/Arial.ttf")
            .fontSize(S::pt(11)).color(simd_float4{0.09f, 0.29f, 0.31f, 1})(label)
    );

    div(S::percent(1), S::percent(1), simd_float4{0.06f, 0.07f, 0.10f, 1})
        .display(gui::Display::Flex)
        .alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::Center)
    (
        div(S::px(area.x), S::px(area.y), simd_float4{0.12f, 0.15f, 0.20f, 1})
            .cornerRadius(S::px(14))(tile)
    );
}

int main() {
    butterfly::run(index);
}
