#include <butterfly.hpp>

#include <array>
#include <fstream>
#include <limits>
#include <print>
#include <string>
#include <string_view>
#include <vector>

namespace layout_test::scenes {
    namespace {
        using gui::span;

        const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";
        const std::string ArialBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";

        gui::Div musicPlayer() {
            using S = gui::Size;
            using gui::div;
            using gui::text;
            using gui::Event;

            return div(S::percent(1.0), S::percent(1.0), simd_float4{0.09,0.09,0.11,1.0})
                .display(gui::Display::Flex)
                .flexDirection(gui::FlexDirection::Col)
                .paddingTop(S::px(28))
            (
                // ── Now Playing bar ──
                div(S::percent(1.0), S::px(64), simd_float4{0.13,0.13,0.16,1.0})
                    .borderColor(simd_float4{0.22,0.22,0.26,1.0})
                    .borderWidth(S::px(1))
                    .flexShrink(S::px(0.0))
                    .display(gui::Display::Flex)
                    .alignItems(gui::AlignItems::Center)
                    .justifyContent(gui::JustifyContent::SpaceBetween)
                    .paddingLeft(S::px(24))
                    .paddingRight(S::px(24))
                (
                    div()
                        .display(gui::Display::Flex)
                        .alignItems(gui::AlignItems::Center)
                        .flexGap(S::px(12))
                    (
                        div(S::px(40), S::px(40), simd_float4{0.18,0.72,0.56,1.0})
                            .cornerRadius(S::px(8))
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::Center)
                        (
                            span().fontSize(S::pt(20)).color(simd_float4{1.0,1.0,1.0,1.0})(text("♪"))
                        ),
                        div()
                            .display(gui::Display::Flex)
                            .flexDirection(gui::FlexDirection::Col)
                            .flexGap(S::px(3))
                        (
                            span().fontSize(S::pt(14)).font(ArialBold).color(simd_float4{0.92,0.92,0.94,1.0})(text("Endless Reverie")),
                            span().fontSize(S::pt(12)).color(simd_float4{0.48,0.48,0.54,1.0})(text("Glass Prism  ·  Mirrors"))
                        )
                    ),
                    div()
                        .display(gui::Display::Flex)
                        .alignItems(gui::AlignItems::Center)
                        .flexGap(S::px(16))
                    (
                        div(S::px(32), S::px(32), simd_float4{0.20,0.20,0.24,1.0})
                            .cornerRadius(S::px(16))
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::Center)
                        (
                            span().fontSize(S::pt(11)).color(simd_float4{0.65,0.65,0.70,1.0})(text("|<"))
                        ),
                        div(S::px(44), S::px(44), simd_float4{0.18,0.72,0.56,1.0})
                            .cornerRadius(S::px(22))
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::Center)
                        (
                            span().fontSize(S::pt(15)).font(ArialBold).color(simd_float4{1.0,1.0,1.0,1.0})(text("||"))
                        ),
                        div(S::px(32), S::px(32), simd_float4{0.20,0.20,0.24,1.0})
                            .cornerRadius(S::px(16))
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::Center)
                        (
                            span().fontSize(S::pt(11)).color(simd_float4{0.65,0.65,0.70,1.0})(text(">|"))
                        )
                    ),
                    div()
                        .display(gui::Display::Flex)
                        .alignItems(gui::AlignItems::Center)
                        .flexGap(S::px(10))
                    (
                        span().fontSize(S::pt(12)).color(simd_float4{0.48,0.48,0.54,1.0})(text("2:14")),
                        div(S::px(100), S::px(4), simd_float4{0.24,0.24,0.28,1.0})
                            .cornerRadius(S::px(2))
                        (
                            div(S::px(48), S::px(4), simd_float4{0.18,0.72,0.56,1.0})
                                .cornerRadius(S::px(2))()
                        ),
                        span().fontSize(S::pt(12)).color(simd_float4{0.48,0.48,0.54,1.0})(text("4:38"))
                    )
                ),
                // ── Body ──
                div(S::percent(1.0), S::percent(1.0), simd_float4{0.0,0.0,0.0,0.0})
                    .display(gui::Display::Flex)
                    .flexGrow(S::px(1))
                (
                    // Left: scrollable playlist
                    div(S::px(260), S::percent(1.0), simd_float4{0.11,0.11,0.14,1.0})
                        .borderColor(simd_float4{0.20,0.20,0.24,1.0})
                        .borderWidth(S::px(1))
                        .flexShrink(S::px(0.0))
                        .paddingTop(S::px(16))
                        .paddingBottom(S::px(16))
                        .overflow(gui::Overflow::Scroll)
                        .display(gui::Display::Flex)
                        .flexDirection(gui::FlexDirection::Col)
                        .flexGap(S::px(1))
                    (
                        div()
                            .paddingLeft(S::px(16))
                            .paddingRight(S::px(16))
                            .paddingBottom(S::px(10))
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            span().fontSize(S::pt(10)).font(ArialBold).color(simd_float4{0.38,0.38,0.44,1.0})(text("PLAYLIST")),
                            span().fontSize(S::pt(10)).color(simd_float4{0.38,0.38,0.44,1.0})(text("12 tracks"))
                        ),
                        // 01 – active
                        div(S::percent(1.0), S::px(52), simd_float4{0.14,0.22,0.20,1.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.18,0.72,0.56,1.0})(text("01")),
                                span().fontSize(S::pt(13)).font(ArialBold).color(simd_float4{0.18,0.72,0.56,1.0})(text("Endless Reverie"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.18,0.72,0.56,1.0})(text("4:38"))
                        ),
                        // 02
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("02")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Crystalline"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("3:52"))
                        ),
                        // 03
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("03")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Pale Shore"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("5:14"))
                        ),
                        // 04
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("04")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Inversion"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("4:07"))
                        ),
                        // 05
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("05")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Soft Architecture"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("6:21"))
                        ),
                        // 06
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("06")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Between Frames"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("3:44"))
                        ),
                        // 07
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("07")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Nocturne Loop"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("4:58"))
                        ),
                        // 08
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("08")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Refract"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("3:30"))
                        ),
                        // 09
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("09")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Diffusion"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("5:02"))
                        ),
                        // 10
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("10")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Afterimage"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("4:15"))
                        ),
                        // 11
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("11")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Threshold"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("7:03"))
                        ),
                        // 12
                        div(S::percent(1.0), S::px(52), simd_float4{0.0,0.0,0.0,0.0})
                            .paddingLeft(S::px(16)).paddingRight(S::px(16))
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).justifyContent(gui::JustifyContent::SpaceBetween)
                        (
                            div().display(gui::Display::Flex).alignItems(gui::AlignItems::Center).flexGap(S::px(12))
                            (
                                span().fontSize(S::pt(11)).color(simd_float4{0.35,0.35,0.42,1.0})(text("12")),
                                span().fontSize(S::pt(13)).color(simd_float4{0.75,0.75,0.80,1.0})(text("Dissolve"))
                            ),
                            span().fontSize(S::pt(12)).color(simd_float4{0.38,0.38,0.44,1.0})(text("4:49"))
                        )
                    ),
                    // Right: album info + scrollable lyrics
                    div(S::percent(1.0), S::percent(1.0), simd_float4{0.10,0.10,0.12,1.0})
                        .flexGrow(S::px(1))
                        .display(gui::Display::Flex)
                        .flexDirection(gui::FlexDirection::Col)
                        .padding(S::px(32))
                        .flexGap(S::px(20))
                    (
                        // Album banner
                        div(S::percent(1.0), S::px(160), simd_float4{0.0,0.0,0.0,0.0})
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .flexGap(S::px(24))
                            .flexShrink(S::px(0.0))
                        (
                            div(S::px(152), S::px(152), simd_float4{0.18,0.72,0.56,1.0})
                                .cornerRadius(S::px(14))
                                .display(gui::Display::Flex)
                                .alignItems(gui::AlignItems::Center)
                                .justifyContent(gui::JustifyContent::Center)
                            (
                                span().fontSize(S::pt(52)).color(simd_float4{1.0,1.0,1.0,1.0})(text("♫"))
                            ),
                            div()
                                .display(gui::Display::Flex)
                                .flexDirection(gui::FlexDirection::Col)
                                .flexGap(S::px(6))
                            (
                                span().fontSize(S::pt(10)).font(ArialBold).color(simd_float4{0.38,0.38,0.44,1.0})(text("ALBUM")),
                                span()
                                    .fontSize(S::pt(30))
                                    .font(ArialBold)
                                    .color(simd_float4{0.92,0.92,0.94,1.0})(text("Mirrors")
                                    .addEventListener(gui::EventType::MouseDown, [](auto& node, Event&) {
                                        node.text(node.text() == "Mirrors" ? "Mirrors — Extended Edition" : "Mirrors");
                                    })),
                                span().fontSize(S::pt(16)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Glass Prism")),
                                span().fontSize(S::pt(12)).color(simd_float4{0.48,0.48,0.54,1.0})(text("2024  ·  Ambient  ·  12 tracks")),
                                div()
                                    .display(gui::Display::Flex)
                                    .flexGap(S::px(10))
                                    .paddingTop(S::px(8))
                                (
                                    div(S::px(96), S::px(32), simd_float4{0.18,0.72,0.56,1.0})
                                        .cornerRadius(S::px(16))
                                        .display(gui::Display::Flex)
                                        .alignItems(gui::AlignItems::Center)
                                        .justifyContent(gui::JustifyContent::Center)
                                    (
                                        span().fontSize(S::pt(13)).font(ArialBold).color(simd_float4{1.0,1.0,1.0,1.0})(text("Play all"))
                                    ),
                                    div(S::px(96), S::px(32), simd_float4{0.20,0.20,0.24,1.0})
                                        .cornerRadius(S::px(16))
                                        .display(gui::Display::Flex)
                                        .alignItems(gui::AlignItems::Center)
                                        .justifyContent(gui::JustifyContent::Center)
                                    (
                                        span().fontSize(S::pt(13)).color(simd_float4{0.72,0.72,0.78,1.0})(text("Shuffle"))
                                    )
                                )
                            )
                        ),
                        // Divider
                        div(S::percent(1.0), S::px(1), simd_float4{0.20,0.20,0.24,1.0})
                            .flexShrink(S::px(0.0))(),
                        // Lyrics label row
                        div()
                            .display(gui::Display::Flex)
                            .alignItems(gui::AlignItems::Center)
                            .justifyContent(gui::JustifyContent::SpaceBetween)
                            .flexShrink(S::px(0.0))
                        (
                            span().fontSize(S::pt(10)).font(ArialBold).color(simd_float4{0.38,0.38,0.44,1.0})(text("LYRICS")),
                            span().fontSize(S::pt(12)).color(simd_float4{0.48,0.48,0.54,1.0})(text("Endless Reverie"))
                        ),
                        // Scrollable lyrics
                        div(S::percent(1.0), S::percent(1.0), simd_float4{0.13,0.13,0.16,1.0})
                            .cornerRadius(S::px(12))
                            .padding(S::px(22))
                            .overflow(gui::Overflow::Scroll)
                            .display(gui::Display::Flex)
                            .flexDirection(gui::FlexDirection::Col)
                            .flexGap(S::px(7))
                            .flexGrow(S::px(1))
                        (
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("Through the glass, a world apart,")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("endless echoes fill the dark.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("Fractures in the silver light —")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.92,0.92,0.94,1.0})(text("Hold a breath and feel the weight")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.92,0.92,0.94,1.0})(text("of every word you couldn't say,")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("mirrored back in shades of grey.")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("I found you at the edge of sleep.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("a promise too fragile to keep.")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("Soft light bends around your face,")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("I chase the outline, lose the trace.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("The mirror holds what time erased —")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("Still you linger in the seams,")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("half-remembered, half in dreams.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("I reach — the surface bends and gleams.")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("I found you at the edge of sleep.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("a promise too fragile to keep.")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(14)).color(simd_float4{0.35,0.35,0.42,1.0})(text("(Instrumental)")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("The glass grows cold, the echo fades,")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("and all that's left is what remains —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.52,0.52,0.58,1.0})(text("a shape of light, a broken name.")),
                            div(S::percent(1.0), S::px(8), simd_float4{0.0,0.0,0.0,0.0})(),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("I found you at the edge of sleep.")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("Reverie, reverie —")),
                            span().fontSize(S::pt(15)).color(simd_float4{0.18,0.72,0.56,1.0})(text("a promise too fragile to keep."))
                        )
                    )
                )
            );        }

        gui::Div sizing() {
            using S = gui::Size;
            using gui::div;

            return div()
                .width(S::percent(1.0))
                .height(S::percent(1.0))
                .backgroundColor(simd_float4{0.04,0.04,0.05,1.0})
                .display(gui::Display::Grid)
                .gridTemplateColumns({S::fr(1.0), S::fr(1.0)})
                .gridTemplateRows({S::fr(1.0), S::fr(1.0)})
                .gridColumnGap(S::px(14))
                .gridRowGap(S::px(14))
                .padding(S::px(24))
            (
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Row)
                    .flexGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(260))
                    .maxWidth(S::px(700))
                    .minHeight(S::px(170))
                (
                    div()
                        .width(S::percent(0.35))
                        .height(S::percent(1.0))
                        .backgroundColor(simd_float4{0.95,0.18,0.22,1.0})
                        .minWidth(S::px(90))
                        .maxWidth(S::px(180))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .width(S::px(140))
                        .height(S::percent(1.0))
                        .backgroundColor(simd_float4{0.10,0.72,0.95,1.0})
                        .minWidth(S::px(100))
                        .maxWidth(S::px(220))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .height(S::percent(1.0))
                        .backgroundColor(simd_float4{0.95,0.84,0.16,1.0})
                        .flexGrow(S::px(1))
                        .minWidth(S::px(80))
                        .maxWidth(S::px(260))
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Col)
                    .flexGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(240))
                    .minHeight(S::px(180))
                    .maxHeight(S::px(360))
                (
                    div()
                        .width(S::percent(1.0))
                        .height(S::percent(0.25))
                        .backgroundColor(simd_float4{0.32,0.95,0.42,1.0})
                        .minHeight(S::px(42))
                        .maxHeight(S::px(90))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .width(S::px(180))
                        .height(S::px(64))
                        .backgroundColor(simd_float4{0.68,0.28,0.96,1.0})
                        .minWidth(S::px(120))
                        .maxWidth(S::px(260))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .width(S::percent(0.75))
                        .backgroundColor(simd_float4{1.00,0.48,0.12,1.0})
                        .flexGrow(S::px(1))
                        .minHeight(S::px(50))
                        .maxHeight(S::px(130))
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::px(140), S::percent(0.5), S::fr(1.0)})
                    .gridTemplateRows({S::px(70), S::percent(0.45), S::fr(1.0)})
                    .gridColumnGap(S::px(10))
                    .gridRowGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(300))
                    .minHeight(S::px(190))
                (
                    div()
                        .backgroundColor(simd_float4{0.00,0.78,0.58,1.0})
                        .minWidth(S::px(90))
                        .minHeight(S::px(46))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .backgroundColor(simd_float4{0.96,0.22,0.62,1.0})
                        .minWidth(S::px(130))
                        .maxWidth(S::px(220))
                        .minHeight(S::px(50))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .backgroundColor(simd_float4{0.98,0.92,0.32,1.0})
                        .minWidth(S::px(80))
                        .maxWidth(S::px(180))
                        .minHeight(S::px(50))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .backgroundColor(simd_float4{0.16,0.36,0.98,1.0})
                        .gridColumn(1, 3)
                        .minHeight(S::px(70))
                        .maxHeight(S::px(120))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .backgroundColor(simd_float4{0.94,0.18,0.18,1.0})
                        .minWidth(S::px(90))
                        .minHeight(S::px(60))
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Row)
                    .flexWrap(gui::FlexWrap::Wrap)
                    .flexGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(260))
                    .minHeight(S::px(180))
                    .maxHeight(S::px(320))
                (
                    div()
                        .width(S::percent(0.4))
                        .height(S::px(54))
                        .backgroundColor(simd_float4{0.16,0.84,0.90,1.0})
                        .minWidth(S::px(110))
                        .maxWidth(S::px(220))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .height(S::px(54))
                        .backgroundColor(simd_float4{0.54,0.28,0.98,1.0})
                        .flexGrow(S::px(1))
                        .minWidth(S::px(90))
                        .maxWidth(S::px(180))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .width(S::px(150))
                        .height(S::px(54))
                        .backgroundColor(simd_float4{0.95,0.84,0.16,1.0})
                        .minWidth(S::px(120))
                        .maxWidth(S::px(210))
                        .cornerRadius(S::px(5))
                    (),
                    div()
                        .width(S::percent(0.65))
                        .height(S::px(54))
                        .backgroundColor(simd_float4{0.32,0.95,0.42,1.0})
                        .minWidth(S::px(160))
                        .maxWidth(S::px(300))
                        .cornerRadius(S::px(5))
                    ()
                )
            );        }

        gui::Div justifyItems() {
            using S = gui::Size;
            using gui::div;

            return div()
                .width(S::percent(1.0))
                .height(S::percent(1.0))
                .backgroundColor(simd_float4{0.04,0.04,0.05,1.0})
                .display(gui::Display::Grid)
                .gridTemplateColumns({S::fr(1.0), S::fr(1.0)})
                .gridTemplateRows({S::fr(1.0), S::fr(1.0)})
                .gridColumnGap(S::px(20))
                .gridRowGap(S::px(20))
                .padding(S::px(40))
            (
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::fr(1.0)})
                    .gridTemplateRows({S::fr(1.0)})
                    .justifyItems(gui::JustifyItems::Start)
                    .alignItems(gui::AlignItems::Center)
                    .padding(S::px(20))
                (
                    div()
                        .width(S::px(120))
                        .height(S::px(80))
                        .backgroundColor(simd_float4{0.95,0.18,0.22,1.0})
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::fr(1.0)})
                    .gridTemplateRows({S::fr(1.0)})
                    .justifyItems(gui::JustifyItems::Center)
                    .alignItems(gui::AlignItems::Center)
                    .padding(S::px(20))
                (
                    div()
                        .width(S::px(120))
                        .height(S::px(80))
                        .backgroundColor(simd_float4{0.32,0.95,0.42,1.0})
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::fr(1.0)})
                    .gridTemplateRows({S::fr(1.0)})
                    .justifyItems(gui::JustifyItems::End)
                    .alignItems(gui::AlignItems::Center)
                    .padding(S::px(20))
                (
                    div()
                        .width(S::px(120))
                        .height(S::px(80))
                        .justifySelf(gui::JustifySelf::Start)
                        .backgroundColor(simd_float4{0.10,0.72,0.95,1.0})
                        .cornerRadius(S::px(5))
                    ()
                ),
                div()
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::fr(1.0)})
                    .gridTemplateRows({S::fr(1.0)})
                    .justifyItems(gui::JustifyItems::Start)
                    .alignItems(gui::AlignItems::Center)
                    .padding(S::px(20))
                (
                    div()
                        .height(S::px(80))
                        .justifySelf(gui::JustifySelf::Stretch)
                        .backgroundColor(simd_float4{0.54,0.28,0.98,1.0})
                        .cornerRadius(S::px(5))
                    ()
                )
            );        }

        gui::Div complex() {
            using S = gui::Size;
            using gui::div;

            return div()
                .width(S::percent(1.0))
                .height(S::percent(1.0))
                .backgroundColor(simd_float4{0.04,0.04,0.05,1.0})
                .display(gui::Display::Grid)
                .gridTemplateColumns({S::px(260), S::percent(0.35), S::fr(1.0)})
                .gridTemplateRows({S::px(178), S::fr(1.0), S::px(148)})
                .gridColumnGap(S::px(14))
                .gridRowGap(S::px(14))
                .padding(S::px(22))
            (
                div()
                    .gridColumn(1, 4)
                    .gridRow(1, 2)
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Row)
                    .flexGap(S::px(12))
                    .padding(S::px(12))
                    .minHeight(S::px(150))
                (
                    div().width(S::px(170)).height(S::percent(1.0)).minWidth(S::px(120)).maxWidth(S::px(220)).backgroundColor(simd_float4{0.00,0.78,0.58,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::percent(0.28)).height(S::percent(1.0)).minWidth(S::px(180)).maxWidth(S::px(420)).backgroundColor(simd_float4{0.96,0.22,0.62,1.0}).cornerRadius(S::px(5))(),
                    div().height(S::percent(1.0)).flexGrow(S::px(1)).minWidth(S::px(180)).maxWidth(S::px(520)).backgroundColor(simd_float4{0.98,0.92,0.32,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::px(140)).height(S::percent(1.0)).minWidth(S::px(110)).maxWidth(S::px(180)).backgroundColor(simd_float4{0.16,0.84,0.90,1.0}).cornerRadius(S::px(5))()
                ),
                div()
                    .gridColumn(1, 2)
                    .gridRow(2, 3)
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Col)
                    .flexGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(220))
                    .minHeight(S::px(220))
                (
                    div().width(S::percent(1.0)).height(S::percent(0.22)).minHeight(S::px(46)).maxHeight(S::px(90)).backgroundColor(simd_float4{0.95,0.18,0.22,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::px(155)).height(S::px(62)).minWidth(S::px(120)).maxWidth(S::px(210)).backgroundColor(simd_float4{0.10,0.72,0.95,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::percent(0.72)).flexGrow(S::px(1)).minHeight(S::px(70)).maxHeight(S::px(180)).backgroundColor(simd_float4{1.00,0.48,0.12,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::percent(0.45)).height(S::px(48)).minWidth(S::px(90)).maxWidth(S::px(150)).backgroundColor(simd_float4{0.54,0.28,0.98,1.0}).cornerRadius(S::px(5))()
                ),
                div()
                    .gridColumn(2, 3)
                    .gridRow(2, 3)
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::px(120), S::percent(0.45), S::fr(1.0)})
                    .gridTemplateRows({S::px(64), S::percent(0.5), S::fr(1.0)})
                    .gridColumnGap(S::px(10))
                    .gridRowGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(300))
                    .minHeight(S::px(220))
                (
                    div().backgroundColor(simd_float4{0.32,0.95,0.42,1.0}).minWidth(S::px(90)).minHeight(S::px(46)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.68,0.28,0.96,1.0}).minWidth(S::px(130)).maxWidth(S::px(240)).minHeight(S::px(50)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.98,0.92,0.32,1.0}).minWidth(S::px(80)).maxWidth(S::px(170)).minHeight(S::px(50)).cornerRadius(S::px(5))(),
                    div().gridColumn(1, 3).backgroundColor(simd_float4{0.16,0.36,0.98,1.0}).minHeight(S::px(74)).maxHeight(S::px(130)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.94,0.18,0.18,1.0}).minWidth(S::px(90)).minHeight(S::px(60)).cornerRadius(S::px(5))(),
                    div().gridColumn(1, 4).backgroundColor(simd_float4{0.16,0.84,0.90,1.0}).minHeight(S::px(46)).maxHeight(S::px(80)).cornerRadius(S::px(5))()
                ),
                div()
                    .gridColumn(3, 4)
                    .gridRow(2, 3)
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Flex)
                    .flexDirection(gui::FlexDirection::Row)
                    .flexWrap(gui::FlexWrap::Wrap)
                    .flexGap(S::px(10))
                    .padding(S::px(12))
                    .minWidth(S::px(260))
                    .minHeight(S::px(220))
                (
                    div().width(S::percent(0.36)).height(S::px(58)).minWidth(S::px(110)).maxWidth(S::px(210)).backgroundColor(simd_float4{0.95,0.84,0.16,1.0}).cornerRadius(S::px(5))(),
                    div().height(S::px(58)).flexGrow(S::px(1)).minWidth(S::px(120)).maxWidth(S::px(240)).backgroundColor(simd_float4{0.00,0.78,0.58,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::px(180)).height(S::px(58)).minWidth(S::px(140)).maxWidth(S::px(220)).backgroundColor(simd_float4{0.96,0.22,0.62,1.0}).cornerRadius(S::px(5))(),
                    div().width(S::percent(0.62)).height(S::px(58)).minWidth(S::px(180)).maxWidth(S::px(340)).backgroundColor(simd_float4{0.16,0.36,0.98,1.0}).cornerRadius(S::px(5))(),
                    div().height(S::px(58)).flexGrow(S::px(1)).minWidth(S::px(90)).maxWidth(S::px(160)).backgroundColor(simd_float4{1.00,0.48,0.12,1.0}).cornerRadius(S::px(5))()
                ),
                div()
                    .gridColumn(1, 4)
                    .gridRow(3, 4)
                    .backgroundColor(simd_float4{0.12,0.12,0.15,1.0})
                    .display(gui::Display::Grid)
                    .gridTemplateColumns({S::percent(0.25), S::px(220), S::fr(1.0), S::px(160)})
                    .gridTemplateRows({S::fr(1.0)})
                    .gridColumnGap(S::px(12))
                    .padding(S::px(12))
                    .minHeight(S::px(120))
                (
                    div().backgroundColor(simd_float4{0.68,0.28,0.96,1.0}).minWidth(S::px(120)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.10,0.72,0.95,1.0}).minWidth(S::px(160)).maxWidth(S::px(220)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.32,0.95,0.42,1.0}).minWidth(S::px(220)).cornerRadius(S::px(5))(),
                    div().backgroundColor(simd_float4{0.95,0.18,0.22,1.0}).minWidth(S::px(120)).cornerRadius(S::px(5))()
                )
            );        }

        gui::Div intrinsicSizing() {
            using S = gui::Size;
            using gui::div;
            using gui::text;

            constexpr auto intrinsicText = "Intrinsic sizing chooses every soft break opportunity";

            return div(S::percent(1.0), S::percent(1.0), simd_float4{0.059,0.071,0.090,1.0})
                .padding(S::px(32))
                .overflow(gui::Overflow::Scroll)
            (
                div(S::minContent(), S::autoSize(), simd_float4{0.078,0.722,0.859,1.0})
                (
                    span()
                        .font(Arial)
                        .fontSize(S::pt(18))
                        .color(simd_float4{0.961,0.969,1.0,1.0})(text(intrinsicText))
                ),

                div(S::maxContent(), S::autoSize(), simd_float4{0.961,0.302,0.459,1.0})
                    .marginTop(S::px(20))
                (
                    span()
                        .font(Arial)
                        .fontSize(S::pt(18))
                        .color(simd_float4{0.961,0.969,1.0,1.0})(text(intrinsicText))
                ),

                div(S::px(360), S::autoSize(), simd_float4{0.149,0.161,0.200,1.0})
                    .marginTop(S::px(20))
                (
                    div(S::fitContent(), S::autoSize(), simd_float4{0.980,0.761,0.200,1.0})
                    (
                        span()
                            .font(Arial)
                            .fontSize(S::pt(18))
                            .color(simd_float4{0.078,0.090,0.110,1.0})(text(intrinsicText))
                    )
                ),

                div(S::px(120), S::autoSize(), simd_float4{0.380,0.922,0.561,1.0})
                    .minWidth(S::maxContent())
                    .marginTop(S::px(20))
                (
                    span()
                        .font(Arial)
                        .fontSize(S::pt(18))
                        .color(simd_float4{0.078,0.090,0.110,1.0})(text(intrinsicText))
                ),

                div(S::px(640), S::autoSize(), simd_float4{0.639,0.420,0.961,1.0})
                    .maxWidth(S::minContent())
                    .marginTop(S::px(20))
                (
                    span()
                        .font(Arial)
                        .fontSize(S::pt(18))
                        .color(simd_float4{0.961,0.969,1.0,1.0})(text(intrinsicText))
                )
            );        }

        gui::Div autoPercentWidth() {
            using S = gui::Size;
            using gui::div;

            return div(S::percent(1.0), S::percent(1.0), simd_float4{0.06,0.07,0.09,1.0})
            (
                div(S::autoSize(), S::autoSize(), simd_float4{0.08,0.72,0.86,1.0}) // blue
                    .position(gui::Position::Absolute)
                    .left(S::px(80))
                    .top(S::px(80))
                (
                    div(S::percent(0.5), S::px(120), simd_float4{0.96,0.30,0.46,1.0}) // pink
                    (
                        div(S::px(600), S::px(80), simd_float4{0.98,0.76,0.20,1.0})()
                    )
                )
            );        }

        gui::Div phaseAShrink() {
            using S = gui::Size;
            using gui::div;
            using gui::text;

            return div(S::percent(1.0), S::percent(1.0), simd_float4{0.06,0.07,0.09,1.0})
                .display(gui::Display::Flex)
                .flexDirection(gui::FlexDirection::Col)
                .alignItems(gui::AlignItems::FlexStart)
                .padding(S::px(48))
                .flexGap(S::px(28))
            (
                span()
                    .font(Arial)
                    .fontSize(S::pt(24))
                    .color(simd_float4{0.96,0.97,1.0,1.0})(text("PHASE A: INDEFINITE PERCENT VS AUTO")),
                span()
                    .font(Arial)
                    .fontSize(S::pt(14))
                    .color(simd_float4{0.70,0.73,0.80,1.0})(text("Compare each cyan percentage target and auto control with the browser reference")),

                span()
                    .font(Arial)
                    .fontSize(S::pt(13))
                    .color(simd_float4{0.98,0.76,0.24,1.0})(text("INDEFINITE WIDTH — 60% TARGET VS AUTO CONTROL")),
                div().display(gui::Display::Flex).alignItems(gui::AlignItems::FlexStart).flexGap(S::px(48))
                (
                    div().display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).alignItems(gui::AlignItems::FlexStart).flexGap(S::px(8))
                    (
                        span().font(Arial).fontSize(S::pt(12)).color(simd_float4{0.38,0.92,0.56,1.0})(text("AUTO CONTROL")),
                        div(S::autoSize(), S::px(112), simd_float4{0.15,0.16,0.20,1.0})
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).padding(S::px(14))
                        (
                            div(S::autoSize(), S::px(76), simd_float4{0.08,0.72,0.86,1.0})
                                .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).padding(S::px(10)).flexGap(S::px(8))
                            (
                                div(S::px(180), S::px(56), simd_float4{0.98,0.76,0.20,1.0})(),
                                div(S::px(120), S::px(56), simd_float4{0.96,0.30,0.46,1.0})()
                            )
                        )
                    ),
                    div().display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).alignItems(gui::AlignItems::FlexStart).flexGap(S::px(8))
                    (
                        span().font(Arial).fontSize(S::pt(12)).color(simd_float4{1.0,0.54,0.22,1.0})(text("60% TARGET")),
                        div(S::autoSize(), S::px(112), simd_float4{0.15,0.16,0.20,1.0})
                            .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).padding(S::px(14))
                        (
                            div(S::percent(0.60), S::px(76), simd_float4{0.08,0.72,0.86,1.0})
                                .display(gui::Display::Flex).alignItems(gui::AlignItems::Center).padding(S::px(10)).flexGap(S::px(8))
                            (
                                div(S::px(180), S::px(56), simd_float4{0.98,0.76,0.20,1.0})(),
                                div(S::px(120), S::px(56), simd_float4{0.96,0.30,0.46,1.0})()
                            )
                        )
                    )
                ),

                span()
                    .font(Arial)
                    .fontSize(S::pt(13))
                    .color(simd_float4{0.98,0.76,0.24,1.0})(text("INDEFINITE HEIGHT — 50% TARGET VS AUTO CONTROL")),
                div().display(gui::Display::Flex).alignItems(gui::AlignItems::FlexStart).flexGap(S::px(48))
                (
                    div().display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).flexGap(S::px(8))
                    (
                        span().font(Arial).fontSize(S::pt(12)).color(simd_float4{0.38,0.92,0.56,1.0})(text("AUTO CONTROL")),
                        div(S::px(360), S::autoSize(), simd_float4{0.15,0.16,0.20,1.0})
                            .display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).alignItems(gui::AlignItems::Stretch).padding(S::px(14))
                        (
                            div(S::percent(1.0), S::autoSize(), simd_float4{0.08,0.72,0.86,1.0})
                                .display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).padding(S::px(10)).flexGap(S::px(8))
                            (
                                div(S::percent(1.0), S::px(72), simd_float4{0.98,0.76,0.20,1.0})(),
                                div(S::percent(1.0), S::px(48), simd_float4{0.96,0.30,0.46,1.0})()
                            )
                        )
                    ),
                    div().display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).flexGap(S::px(8))
                    (
                        span().font(Arial).fontSize(S::pt(12)).color(simd_float4{1.0,0.54,0.22,1.0})(text("50% TARGET")),
                        div(S::px(360), S::autoSize(), simd_float4{0.15,0.16,0.20,1.0})
                            .display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).alignItems(gui::AlignItems::Stretch).padding(S::px(14))
                        (
                            div(S::percent(1.0), S::percent(0.50), simd_float4{0.08,0.72,0.86,1.0})
                                .display(gui::Display::Flex).flexDirection(gui::FlexDirection::Col).padding(S::px(10)).flexGap(S::px(8))
                            (
                                div(S::percent(1.0), S::px(72), simd_float4{0.98,0.76,0.20,1.0})(),
                                div(S::percent(1.0), S::px(48), simd_float4{0.96,0.30,0.46,1.0})()
                            )
                        )
                    )
                )
            );        }

        struct Scene {
            std::string_view name;
            gui::Div (*build)();
        };

        constexpr std::array scenes{
            Scene{"phase-a-shrink", phaseAShrink},
            Scene{"auto-percent-width", autoPercentWidth},
            Scene{"music-player", musicPlayer},
            Scene{"intrinsic-sizing", intrinsicSizing},
            Scene{"sizing", sizing},
            Scene{"justify-items", justifyItems},
            Scene{"complex", complex},
        };
    }

    void buildBrowser() {
        using S = gui::Size;
        using gui::div;
        using gui::text;
        using gui::Event;
        using gui::EventType;

        constexpr float offscreen = 10000.0f;
        constexpr int leftArrow = 123;
        constexpr int rightArrow = 124;
        constexpr int downArrow = 125;
        constexpr int upArrow = 126;

        auto publishSelection = [](std::string_view name) {
            std::ofstream{"/tmp/gui-layout-current-scene"} << name;
        };

        auto browser = div()
            .position(gui::Position::Relative)
            .width(S::percent(1.0))
            .height(S::percent(1.0));

        std::vector<gui::Div> panels;
        panels.reserve(scenes.size());

        for (size_t index = 0; index < scenes.size(); ++index) {
            auto panel = div()
                .position(gui::Position::Absolute)
                .left(S::px(index == 0 ? 0.0f : offscreen))
                .top(S::px(0))
                .width(S::percent(1.0))
                .height(S::percent(1.0));

            panel(scenes[index].build());
            browser(panel);
            panels.push_back(panel);
        }

        auto sceneName = text(std::string{scenes.front().name});
        auto label = div()
            .position(gui::Position::Fixed)
            .top(S::px(8))
            .padding(S::px(6))
            .zIndex(std::numeric_limits<int64_t>::max())
            .backgroundColor(simd_float4{0.0, 0.0, 0.0, 0.82})
            .font(ArialBold)
            .fontSize(S::pt(12))
            .color(simd_float4{1.0, 1.0, 1.0, 1.0})
        (
            sceneName
        );
        browser(label);

        browser.addEventListener(EventType::KeyDown,
            [panels, sceneName, publishSelection, selected = size_t{0}](auto&, Event& event) mutable {
                const int keyCode = event.get<EventType::KeyDown>().keyCode;
                const bool previous = keyCode == leftArrow || keyCode == upArrow;
                const bool next = keyCode == rightArrow || keyCode == downArrow;
                if (!previous && !next) return;

                panels[selected].left(S::px(offscreen));
                selected = previous
                    ? (selected + panels.size() - 1) % panels.size()
                    : (selected + 1) % panels.size();
                panels[selected].left(S::px(0));

                sceneName.text(std::string{scenes[selected].name});
                publishSelection(scenes[selected].name);
                event.stopPropagation();
                std::println("layout scene [{}/{}]: {}", selected + 1, panels.size(), scenes[selected].name);
            }
        );

        publishSelection(scenes.front().name);
        std::println("layout scene [1/{}]: {}", scenes.size(), scenes.front().name);
    }
}

int main() {
    butterfly::run(layout_test::scenes::buildBrowser);
}
