#include <butterfly.hpp>
#include <string>

void index() {
    using gui::div;
    using gui::image;
    using gui::span;
    using gui::text;
    using gui::Event;
    using S = gui::Size;
    using gui::Display;
    using gui::FlexDirection;
    using gui::AlignItems;
    using gui::JustifyContent;
    using gui::EventType;

    const std::string ArialBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
    const std::string SFMono = "/System/Library/Fonts/SFNSMono.ttf";
    const std::string DINAlternateBold = "/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf";

    constexpr simd_float4 desk        {0.941, 0.937, 0.925, 1.0};
    constexpr simd_float4 paper       {1.000, 1.000, 1.000, 1.0};
    constexpr simd_float4 cream       {0.992, 0.973, 0.925, 1.0};
    constexpr simd_float4 ink         {0.129, 0.129, 0.153, 1.0};
    constexpr simd_float4 muted       {0.478, 0.478, 0.510, 1.0};
    constexpr simd_float4 rule        {0.871, 0.863, 0.839, 1.0};
    constexpr simd_float4 tangerine   {1.000, 0.502, 0.200, 1.0};
    constexpr simd_float4 grape       {0.435, 0.271, 0.831, 1.0};
    constexpr simd_float4 mint        {0.180, 0.741, 0.545, 1.0};
    constexpr simd_float4 slate       {0.239, 0.271, 0.325, 1.0};

    constexpr simd_float4 umbraSoft   {0.0, 0.0, 0.0, 0.16};
    constexpr simd_float4 umbraHard   {0.0, 0.0, 0.0, 1.00};
    constexpr simd_float4 umbraLift   {0.0, 0.0, 0.0, 0.26};
    constexpr simd_float4 umbraWell   {0.0, 0.0, 0.0, 0.32};
    constexpr simd_float4 grapeGlow   {0.435, 0.271, 0.831, 0.55};
    constexpr simd_float4 mintGlow    {0.180, 0.741, 0.545, 0.60};

    constexpr auto butterflyPath = "/Users/treja/projects/gui/assets/butterfly.png";
    constexpr auto coverPath = "/Users/treja/projects/gui/assets/loveless.jpg";

    auto caption = [&](const char* title, const char* spec) {
        return div()
            .display(Display::Flex)
            .flexDirection(FlexDirection::Col)
            .flexGap(S::px(3))
        (
            span().font(ArialBold).fontSize(S::pt(12)).color(ink)(text(title)),
            span().font(SFMono).fontSize(S::pt(9)).color(muted)(text(spec))
        );
    };

    auto cell = [&](auto&& subject, const char* title, const char* spec) {
        return div()
            .width(S::px(220))
            .display(Display::Flex)
            .flexDirection(FlexDirection::Col)
            .alignItems(AlignItems::Center)
            .flexGap(S::px(18))
            .paddingTop(S::px(24))
            .paddingBottom(S::px(12))
        (
            subject,
            caption(title, spec)
        );
    };

    div(S::percent(1.0), S::percent(1.0), desk)
        .padding(S::px(36))
        .overflow(gui::Overflow::Scroll)
    (
        div()
            .display(Display::Flex)
            .flexDirection(FlexDirection::Col)
            .flexGap(S::px(8))
            .marginBottom(S::px(28))
        (
            span().font(DINAlternateBold).fontSize(S::pt(26)).color(ink)(text("ELEVATION")),
            span()
                .font(SFMono).fontSize(S::pt(11)).color(muted)(text("box-shadow on divs and images · hover the button, click to press it"))
        ),
        div().height(S::px(1)).backgroundColor(rule)(),

        div()
            .display(Display::Flex)
            .flexWrap(gui::FlexWrap::Wrap)
            .flexGap(S::px(12))
            .justifyContent(JustifyContent::Center)
        (
            // 1. Soft ambient lift; the bread-and-butter card shadow.
            cell(
                div(S::px(140), S::px(100), paper)
                    .cornerRadius(S::px(12))
                    .shadowOffsetY(S::px(8))
                    .shadowBlur(S::px(24))
                    .shadowColor(umbraSoft)
                (),
                "Soft card", "0 8 24 0 · rgba(0,0,0,.16)"
            ),

            // 2. Hard offset; blur 0 goes through the sharp-edge AA path.
            cell(
                div(S::px(140), S::px(100), cream)
                    .borderWidth(S::px(2))
                    .borderColor(ink)
                    .shadowOffsetX(S::px(8))
                    .shadowOffsetY(S::px(8))
                    .shadowColor(umbraHard)
                (),
                "Brutalist", "8 8 0 0 · #000"
            ),

            // 3. Negative spread pulls the shadow in under the box; only the blur leaks out.
            cell(
                div(S::px(140), S::px(100), paper)
                    .cornerRadius(S::px(50))
                    .shadowOffsetY(S::px(14))
                    .shadowBlur(S::px(20))
                    .shadowSpread(S::px(-10))
                    .shadowColor(umbraLift)
                (),
                "Pill, negative spread", "0 14 20 -10"
            ),

            // 4. Colored glow; spread without offset.
            cell(
                div(S::px(140), S::px(100), grape)
                    .cornerRadius(S::px(16))
                    .shadowBlur(S::px(32))
                    .shadowSpread(S::px(2))
                    .shadowColor(grapeGlow)
                (),
                "Glow", "0 0 32 2 · grape 55%"
            ),

            // 5. Inset well on a div; shadow sits above the fill, under the border.
            cell(
                div(S::px(140), S::px(100), cream)
                    .cornerRadius(S::px(10))
                    .borderWidth(S::px(1))
                    .borderColor(rule)
                    .shadowInset(true)
                    .shadowOffsetY(S::px(4))
                    .shadowBlur(S::px(10))
                    .shadowColor(umbraWell)
                (),
                "Inset well", "inset 0 4 10 0"
            ),

            // 6. Mismatched elliptical corners with positive spread; exercises the
            //    nonlinear radius growth where radius < spread.
            cell(
                div(S::px(140), S::px(100), tangerine)
                    .cornerRadiusTopLeft(S::px(48))
                    .cornerRadiusTopRight(S::px(4))
                    .cornerRadiusBottomRight(S::px(30))
                    .cornerRadiusBottomLeft(S::px(0))
                    .shadowOffsetY(S::px(6))
                    .shadowBlur(S::px(10))
                    .shadowSpread(S::px(12))
                    .shadowColor(umbraSoft)
                (),
                "Uneven corners + spread", "0 6 10 12"
            ),

            // 7. Percent offsets resolve against the box.
            cell(
                div(S::px(140), S::px(100), slate)
                    .cornerRadius(S::px(6))
                    .shadowOffsetX(S::percent(0.1))
                    .shadowOffsetY(S::percent(0.1))
                    .shadowBlur(S::px(2))
                    .shadowColor(mintGlow)
                (),
                "Percent offset", "10% 10% 2 0"
            ),

            // 8. Image with a drop shadow; the quad grows but UVs stay on the original rect.
            cell(
                image(butterflyPath, S::px(140), S::px(100))
                    .cornerRadius(S::px(12))
                    .shadowOffsetY(S::px(10))
                    .shadowBlur(S::px(22))
                    .shadowColor(umbraLift),
                "Image drop", "0 10 22 0"
            ),

            // 9. Image with an inset vignette over the texture.
            cell(
                image(coverPath, S::px(140), S::px(100))
                    .cornerRadius(S::px(12))
                    .borderWidth(S::px(2))
                    .borderColor(paper)
                    .shadowInset(true)
                    .shadowBlur(S::px(28))
                    .shadowSpread(S::px(4))
                    .shadowColor(umbraWell),
                "Image vignette", "inset 0 0 28 4"
            ),

            // 10. Interactive: hover lifts, click presses into an inset shadow.
            cell(
                div(S::px(140), S::px(100), mint)
                    .cornerRadius(S::px(14))
                    .display(Display::Flex)
                    .alignItems(AlignItems::Center)
                    .justifyContent(JustifyContent::Center)
                    .shadowOffsetY(S::px(4))
                    .shadowBlur(S::px(10))
                    .shadowColor(umbraSoft)
                    .addEventListener(EventType::MouseEnter, [](auto& node, Event&) {
                        if (node.shadowInset().value_or(false)) {
                            return;
                        }

                        node.shadowOffsetY(S::px(12))
                            .shadowBlur(S::px(28))
                            .shadowColor(umbraLift);
                    })
                    .addEventListener(EventType::MouseLeave, [](auto& node, Event&) {
                        if (node.shadowInset().value_or(false)) {
                            return;
                        }

                        node.shadowOffsetY(S::px(4))
                            .shadowBlur(S::px(10))
                            .shadowColor(umbraSoft);
                    })
                    .addEventListener(EventType::Click, [](auto& node, Event&) {
                        bool pressed = !node.shadowInset().value_or(false);
                        node.shadowInset(pressed);

                        if (pressed) {
                            node.shadowOffsetY(S::px(3))
                                .shadowBlur(S::px(8))
                                .shadowColor(umbraWell);
                        } else {
                            node.shadowOffsetY(S::px(12))
                                .shadowBlur(S::px(28))
                                .shadowColor(umbraLift);
                        }
                    })
                (
                    span().font(ArialBold).fontSize(S::pt(12)).color(paper)(text("press me"))
                ),
                "Interactive", "hover: lift · click: inset"
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
