#include <butterfly.hpp>
#include <memory>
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

    constexpr simd_float4 bg          {0.043, 0.063, 0.086, 1.0};
    constexpr simd_float4 panel       {0.082, 0.110, 0.149, 1.0};
    constexpr simd_float4 raised      {0.114, 0.149, 0.200, 1.0};
    constexpr simd_float4 hover       {0.153, 0.196, 0.259, 1.0};
    constexpr simd_float4 outline     {0.165, 0.208, 0.267, 1.0};
    constexpr simd_float4 ink         {0.949, 0.957, 0.969, 1.0};
    constexpr simd_float4 muted       {0.541, 0.592, 0.671, 1.0};
    constexpr simd_float4 coral       {1.000, 0.420, 0.290, 1.0};
    constexpr simd_float4 coralDim    {0.286, 0.157, 0.141, 1.0};
    constexpr simd_float4 cyan        {0.290, 0.816, 1.000, 1.0};
    constexpr simd_float4 transparent {0.0, 0.0, 0.0, 0.0};

    constexpr simd_float4 avatarA {0.980, 0.761, 0.200, 1.0};
    constexpr simd_float4 avatarB {0.380, 0.922, 0.561, 1.0};
    constexpr simd_float4 avatarC {0.639, 0.420, 0.961, 1.0};
    constexpr simd_float4 avatarD {0.961, 0.302, 0.459, 1.0};
    constexpr simd_float4 avatarE {0.290, 0.816, 1.000, 1.0};

    constexpr auto coverPath = "/Users/treja/projects/gui/assets/loveless.jpg";
    const std::string SF = "/System/Library/Fonts/SFNS.ttf";
    const std::string NewYork = "/System/Library/Fonts/NewYork.ttf";

    auto chip = [&](const char* label, simd_float4 fg, simd_float4 fill) {
        return div()
            .backgroundColor(fill)
            .height(S::px(22))
            .paddingLeft(S::px(9))
            .paddingRight(S::px(9))
            .cornerRadiusTopLeft(S::px(11))
            .cornerRadiusBottomRight(S::px(11))
            .cornerRadiusTopRight(S::px(3))
            .cornerRadiusBottomLeft(S::px(3))
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
        (
            span().font(SFMono).fontSize(S::pt(10)).color(fg)(text(label))
        );
    };

    auto button = [&](const char* label, simd_float4 fill, simd_float4 hoverFill, simd_float4 fg) {
        return div()
            .backgroundColor(fill)
            .height(S::px(36))
            .flexGrow(S::px(1))
            .cornerRadius(S::px(8))
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .justifyContent(JustifyContent::Center)
            .addEventListener(EventType::MouseEnter, [hoverFill](auto& node, Event&) {
                node.backgroundColor(hoverFill);
            })
            .addEventListener(EventType::MouseLeave, [fill](auto& node, Event&) {
                node.backgroundColor(fill);
            })
        (
            span().font(ArialBold).fontSize(S::pt(12)).color(fg)(text(label))
        );
    };

    auto row = [&](const char* initials, const char* artist, const char* meta, const char* genre, simd_float4 avatar) {
        auto selected = std::make_shared<bool>(false);

        return div()
            .backgroundColor(transparent)
            .height(S::px(58))
            .flexShrink(S::px(0))
            .paddingLeft(S::px(12))
            .paddingRight(S::px(12))
            .cornerRadius(S::px(10))
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .flexGap(S::px(12))
            .addEventListener(EventType::MouseEnter, [selected](auto& node, Event&) {
                if (!*selected) {
                    node.backgroundColor(hover);
                }
            })
            .addEventListener(EventType::MouseLeave, [selected](auto& node, Event&) {
                if (!*selected) {
                    node.backgroundColor(transparent);
                }
            })
            .addEventListener(EventType::Click, [selected](auto& node, Event&) {
                *selected = !*selected;

                if (*selected) {
                    node.backgroundColor(coralDim);
                } else {
                    node.backgroundColor(hover);
                }
            })
        (
            div(S::px(36), S::px(36), avatar)
                .flexShrink(S::px(0))
                .cornerRadius(S::px(18))
                .display(Display::Flex)
                .alignItems(AlignItems::Center)
                .justifyContent(JustifyContent::Center)
            (
                span().font(DINAlternateBold).fontSize(S::pt(12)).color(bg)(text(initials))
            ),
            div()
                .flexGrow(S::px(1))
                .minWidth(S::px(0))
                .display(Display::Flex)
                .flexDirection(FlexDirection::Col)
                .flexGap(S::px(3))
            (
                span().font(ArialBold).fontSize(S::pt(13)).color(ink)(text(artist)),
                span().font(SFMono).fontSize(S::pt(10)).color(muted)(text(meta))
            ),
            chip(genre, muted, raised)
        );
    };

    auto section = [&](const char* letter, const char* count, auto&&... rows) {
        return div()
            .display(Display::Flex)
            .flexDirection(FlexDirection::Col)
            .flexGap(S::px(2))
        (
            div()
                .position(gui::Position::Sticky)
                .top(S::px(0))
                .zIndex(1)
                .backgroundColor(panel)
                .height(S::px(34))
                .flexShrink(S::px(0))
                .paddingLeft(S::px(12))
                .paddingRight(S::px(12))
                .display(Display::Flex)
                .alignItems(AlignItems::Center)
                .justifyContent(JustifyContent::SpaceBetween)
            (
                span().font(DINAlternateBold).fontSize(S::pt(15)).color(coral)(text(letter)),
                span().font(SFMono).fontSize(S::pt(10)).color(muted)(text(count))
            ),
            rows...
        );
    };

    auto stat = [&](const char* label, const char* value) {
        return div()
            .display(Display::Flex)
            .justifyContent(JustifyContent::SpaceBetween)
        (
            span().font(SF).fontSize(S::pt(11)).color(muted)(text(label)),
            span().font(SFMono).fontSize(S::pt(11)).color(ink)(text(value))
        );
    };

    div(S::percent(1.0), S::percent(1.0), bg)
        .paddingTop(S::px(28))
        .display(Display::Flex)
        .flexDirection(FlexDirection::Col)
    (
        // Top bar
        div()
            .height(S::px(56))
            .flexShrink(S::px(0))
            .paddingLeft(S::px(20))
            .paddingRight(S::px(20))
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .justifyContent(JustifyContent::SpaceBetween)
        (
            div()
                .display(Display::Flex)
                .alignItems(AlignItems::Center)
                .flexGap(S::px(12))
            (
                div(S::px(30), S::px(30), coral)
                    .cornerRadiusTopLeft(S::px(15))
                    .cornerRadiusBottomRight(S::px(15))
                    .cornerRadiusTopRight(S::px(4))
                    .cornerRadiusBottomLeft(S::px(4))
                (),
                span().font(DINAlternateBold).fontSize(S::pt(20)).color(ink)(text("CRATES")),
                span().font(SFMono).fontSize(S::pt(11)).color(muted)(text("16 records · 6 shelves"))
            ),
            div()
                .display(Display::Flex)
                .alignItems(AlignItems::Center)
                .flexGap(S::px(8))
            (
                div()
                    .backgroundColor(panel)
                    .borderColor(outline)
                    .borderWidth(S::px(1))
                    .height(S::px(34))
                    .paddingLeft(S::px(14))
                    .paddingRight(S::px(80))
                    .cornerRadius(S::px(17))
                    .display(Display::Flex)
                    .alignItems(AlignItems::Center)
                (
                    span().font(SF).fontSize(S::pt(12)).color(muted)(text("Search the shelf"))
                ),
                div()
                    .backgroundColor(raised)
                    .height(S::px(34))
                    .paddingLeft(S::px(14))
                    .paddingRight(S::px(14))
                    .cornerRadius(S::px(17))
                    .display(Display::Flex)
                    .alignItems(AlignItems::Center)
                    .addEventListener(EventType::Click, [on = false](auto& node, Event&) mutable {
                        on = !on;

                        if (on) {
                            node.backgroundColor(coral);
                        } else {
                            node.backgroundColor(raised);
                        }
                    })
                (
                    span().font(ArialBold).fontSize(S::pt(12)).color(ink)(text("Shuffle"))
                )
            )
        ),

        // Body
        div()
            .flexGrow(S::px(1))
            .minHeight(S::px(0))
            .paddingLeft(S::px(20))
            .paddingRight(S::px(20))
            .paddingBottom(S::px(20))
            .display(Display::Flex)
            .flexGap(S::px(16))
        (
            // Shelf: scrollport with sticky letter headers
            div()
                .backgroundColor(panel)
                .borderColor(outline)
                .borderWidth(S::px(1))
                .cornerRadius(S::px(14))
                .flexGrow(S::px(1))
                .minWidth(S::px(0))
                .paddingLeft(S::px(8))
                .paddingRight(S::px(8))
                .overflow(gui::Overflow::Scroll)
            (
                div()
                    .display(Display::Flex)
                    .flexDirection(FlexDirection::Col)
                    .flexGap(S::px(10))
                    .paddingBottom(S::px(12))
                (
                    section("A", "3 records",
                        row("AT", "Aphex Twin",      "Selected Ambient Works 85-92 · 1992", "ambient",   avatarA),
                        row("AU", "Autechre",        "Amber · 1994",                        "idm",       avatarB),
                        row("AL", "Alvvays",         "Antisocialites · 2017",               "indie",     avatarC)
                    ),
                    section("B", "4 records",
                        row("BC", "Boards of Canada","Music Has the Right to Children · 1998", "electronic", avatarD),
                        row("BR", "Broadcast",       "Tender Buttons · 2005",               "pop",       avatarE),
                        row("BU", "Burial",          "Untrue · 2007",                       "garage",    avatarA),
                        row("BH", "Beach House",     "Teen Dream · 2010",                   "dream pop", avatarB)
                    ),
                    section("C", "2 records",
                        row("CT", "Cocteau Twins",   "Heaven or Las Vegas · 1990",          "dream pop", avatarC),
                        row("CA", "Caribou",         "Swim · 2010",                         "electronic", avatarD)
                    ),
                    section("D", "3 records",
                        row("DP", "Daft Punk",       "Discovery · 2001",                    "house",     avatarE),
                        row("DS", "DJ Shadow",       "Endtroducing..... · 1996",            "trip hop",  avatarA),
                        row("DH", "Deerhunter",      "Halcyon Digest · 2010",               "indie",     avatarB)
                    ),
                    section("M", "2 records",
                        row("MB", "My Bloody Valentine", "Loveless · 1991",                 "shoegaze",  avatarD),
                        row("MA", "Massive Attack",  "Mezzanine · 1998",                    "trip hop",  avatarC)
                    ),
                    section("S", "2 records",
                        row("SL", "Slowdive",        "Souvlaki · 1993",                     "shoegaze",  avatarE),
                        row("ST", "Stereolab",       "Dots and Loops · 1997",               "post-rock", avatarA)
                    )
                )
            ),

            // Now playing
            div()
                .width(S::px(300))
                .flexShrink(S::px(0))
                .backgroundColor(panel)
                .borderColor(outline)
                .borderWidth(S::px(1))
                .cornerRadius(S::px(14))
                .padding(S::px(16))
                .display(Display::Flex)
                .flexDirection(FlexDirection::Col)
                .flexGap(S::px(14))
            (
                div()
                    .position(gui::Position::Relative)
                    .width(S::percent(1.0))
                    .height(S::autoSize())
                    .aspectRatio(1, 1)
                (
                    image(coverPath, S::percent(1.0), S::autoSize())
                        .aspectRatio(1, 1)
                        .cornerRadius(S::px(10)),
                    div()
                        .position(gui::Position::Absolute)
                        .top(S::px(10))
                        .right(S::px(10))
                        .backgroundColor(coral)
                        .height(S::px(22))
                        .paddingLeft(S::px(9))
                        .paddingRight(S::px(9))
                        .cornerRadius(S::px(11))
                        .display(Display::Flex)
                        .alignItems(AlignItems::Center)
                    (
                        span().font(DINAlternateBold).fontSize(S::pt(10)).color(bg)(text("NOW PLAYING"))
                    )
                ),
                div()
                    .display(Display::Flex)
                    .flexDirection(FlexDirection::Col)
                    .flexGap(S::px(3))
                (
                    span().font(NewYork).fontSize(S::pt(22)).color(ink)(text("Loveless")),
                    span().font(SF).fontSize(S::pt(12)).color(muted)(text("My Bloody Valentine · 1991"))
                ),
                div()
                    .display(Display::Flex)
                    .flexWrap(gui::FlexWrap::Wrap)
                    .flexGap(S::px(6))
                (
                    chip("shoegaze", cyan, raised),
                    chip("creation records", cyan, raised),
                    chip("remastered", cyan, raised),
                    chip("vinyl", cyan, raised),
                    chip("11 tracks", cyan, raised)
                ),
                div()
                    .display(Display::Flex)
                    .flexDirection(FlexDirection::Col)
                    .flexGap(S::px(6))
                (
                    div()
                        .display(Display::Flex)
                        .justifyContent(JustifyContent::SpaceBetween)
                    (
                        span().font(ArialBold).fontSize(S::pt(12)).color(ink)(text("Only Shallow")),
                        span().font(SFMono).fontSize(S::pt(10)).color(muted)(text("01:58 / 04:17"))
                    ),
                    div()
                        .width(S::percent(1.0))
                        .height(S::px(6))
                        .backgroundColor(raised)
                        .cornerRadius(S::px(3))
                    (
                        div()
                            .width(S::percent(0.46))
                            .height(S::percent(1.0))
                            .backgroundColor(coral)
                            .cornerRadius(S::px(3))
                        ()
                    )
                ),
                div()
                    .display(Display::Flex)
                    .flexGap(S::px(8))
                (
                    button("Play", coral, avatarA, bg),
                    button("Queue", raised, hover, ink)
                ),
                div().height(S::px(1)).backgroundColor(outline)(),
                div()
                    .display(Display::Flex)
                    .flexDirection(FlexDirection::Col)
                    .flexGap(S::px(8))
                (
                    stat("Pressing", "1991 · UK first"),
                    stat("Condition", "VG+ / VG+"),
                    stat("Last played", "3 days ago"),
                    stat("Plays", "27")
                )
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
