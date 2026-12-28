#include <butterfly.hpp>
#include <string>
#include <vector>

void index() {
    using gui::div;
    using gui::span;
    using gui::svg;
    using gui::text;
    using S = gui::Size;
    using gui::Display;
    using gui::FlexDirection;
    using gui::AlignItems;
    using gui::JustifyContent;
    using gui::Overflow;

    constexpr auto rgb = [](int r, int g, int b, float a = 1.0f) {
        return simd_float4{r / 255.0f, g / 255.0f, b / 255.0f, a};
    };

    const auto page   = rgb(255, 255, 255);
    const auto paper  = rgb(246, 246, 239);
    const auto orange = rgb(255, 102, 0);
    const auto ink    = rgb(0, 0, 0);
    const auto muted  = rgb(130, 130, 130);
    const auto white  = rgb(255, 255, 255);

    const std::string Verdana     = "/System/Library/Fonts/Supplemental/Verdana.ttf";
    const std::string VerdanaBold = "/System/Library/Fonts/Supplemental/Verdana Bold.ttf";
    constexpr auto A = "/Users/treja/projects/gui/assets/clones/";

    struct Story {
        std::string title;
        std::string site;
        int points;
        std::string user;
        std::string age;
        int comments;
    };

    const std::vector<Story> stories {
        {"Show HN: A declarative, GPU-rendered UI library that follows the CSS spec", "github.com/taanishr", 412, "taanishr", "3 hours ago", 128},
        {"Signed distance functions for rounded rectangles, explained", "iquilezles.org", 287, "sdfnerd", "5 hours ago", 64},
        {"The CSS flexbox algorithm is smaller than you think", "drafts.csswg.org", 203, "rachelandrew", "6 hours ago", 91},
        {"Why text shaping is still hard in 2026", "harfbuzz.github.io", 356, "behdad", "7 hours ago", 142},
        {"Metal 4 performance notes from a year of shipping", "developer.apple.com", 118, "gpu_person", "8 hours ago", 37},
        {"Ask HN: What are you building on weekends?", "", 94, "dang_fan", "9 hours ago", 311},
        {"A tour of grid track sizing, with diagrams", "css-tricks.com", 176, "jensimmons", "10 hours ago", 48},
        {"FreeType 2.14 released", "freetype.org", 88, "wlemberg", "11 hours ago", 22},
        {"How browsers decide what 'auto' means", "web.dev", 241, "tabatkins", "12 hours ago", 77},
        {"Writing a bidi algorithm from scratch", "unicode.org", 132, "rtlwriter", "13 hours ago", 29},
        {"Show HN: I cloned Wikipedia with my own layout engine", "github.com/taanishr", 67, "taanishr", "14 hours ago", 18},
        {"The surprising cost of anti-aliasing in fragment shaders", "blog.demofox.org", 154, "atrix256", "15 hours ago", 41},
        {"Sticky positioning is a scroll-container story", "developer.mozilla.org", 99, "mdn_writer", "16 hours ago", 25},
        {"Launch HN: Butterfly (YC S26) - native UI with web-grade layout", "butterfly.dev", 188, "founder", "17 hours ago", 103},
        {"Percentages, cycles, and intrinsic sizes", "w3.org", 73, "fantasai", "18 hours ago", 16},
    };

    auto navLink = [&](const char* label) {
        return span().font(Verdana).fontSize(S::pt(10)).color(ink)(text(label));
    };

    auto navSeparator = [&]() {
        return span().font(Verdana).fontSize(S::pt(10)).color(ink)(text("|"));
    };

    auto footerLink = [&](const char* label) {
        return span().font(Verdana).fontSize(S::pt(8)).color(ink)(text(label));
    };

    auto footerSeparator = [&]() {
        return span().font(Verdana).fontSize(S::pt(8)).color(ink)(text("|"));
    };

    auto storyRow = [&](int rank, const Story& story) {
        std::string subtext = std::to_string(story.points) + " points by " + story.user + " " + story.age
            + " | hide | " + std::to_string(story.comments) + " comments";

        auto titleLine = div().display(Display::Flex).alignItems(AlignItems::Center)(
            div().width(S::px(26)).flexShrink(S::px(0)).display(Display::Flex).justifyContent(JustifyContent::FlexEnd)(
                span().font(Verdana).fontSize(S::pt(10)).color(muted)(text(std::to_string(rank) + "."))
            ),
            div().width(S::px(18)).flexShrink(S::px(0)).display(Display::Flex).justifyContent(JustifyContent::Center)(
                svg(std::string(A) + "hn-upvote.svg", S::px(10), S::px(10))
            ),
            span().font(Verdana).fontSize(S::pt(10)).color(ink)(text(story.title))
        );

        if (!story.site.empty()) {
            titleLine(
                span().font(Verdana).fontSize(S::pt(8)).color(muted).marginLeft(S::px(5))(text("(" + story.site + ")"))
            );
        }

        return div().width(S::percent(1.0)).marginBottom(S::px(6))(
            titleLine,
            div().paddingLeft(S::px(44)).marginTop(S::px(2))(
                span().font(Verdana).fontSize(S::pt(7)).color(muted)(text(subtext))
            )
        );
    };

    auto storyList = div().width(S::percent(1.0)).paddingTop(S::px(8));

    for (size_t i = 0; i < stories.size(); ++i) {
        storyList(storyRow(static_cast<int>(i) + 1, stories[i]));
    }

    div(S::percent(1.0), S::percent(1.0), page)
        .overflow(Overflow::Scroll)
        .display(Display::Flex)
        .justifyContent(JustifyContent::Center)
        .paddingTop(S::px(8))
    (
        div(S::percent(0.85), S::autoSize(), paper)(
            // ── Header ──
            div(S::percent(1.0), S::autoSize(), orange)
                .display(Display::Flex)
                .alignItems(AlignItems::Center)
                .justifyContent(JustifyContent::SpaceBetween)
                .padding(S::px(2))
                .paddingRight(S::px(6))
            (
                div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(4))(
                    div(S::px(18), S::px(18), orange)
                        .borderColor(white).borderWidth(S::px(1))
                        .marginRight(S::px(2))
                        .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::Center)
                    (
                        span().font(VerdanaBold).fontSize(S::pt(9)).color(white)(text("Y"))
                    ),
                    span().font(VerdanaBold).fontSize(S::pt(10)).color(ink).marginRight(S::px(6))(text("Hacker News")),
                    navLink("new"), navSeparator(),
                    navLink("past"), navSeparator(),
                    navLink("comments"), navSeparator(),
                    navLink("ask"), navSeparator(),
                    navLink("show"), navSeparator(),
                    navLink("jobs"), navSeparator(),
                    navLink("submit")
                ),
                navLink("login")
            ),

            // ── Stories ──
            storyList,

            div().paddingLeft(S::px(44)).paddingTop(S::px(4)).paddingBottom(S::px(12))(
                span().font(Verdana).fontSize(S::pt(10)).color(ink)(text("More"))
            ),

            // ── Footer ──
            div().width(S::percent(1.0)).paddingTop(S::px(10)).paddingBottom(S::px(24))
                .borderColor(orange).borderTopWidth(S::px(2))
                .display(Display::Flex).flexDirection(FlexDirection::Col).alignItems(AlignItems::Center).flexGap(S::px(12))
            (
                div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(4))(
                    footerLink("Guidelines"), footerSeparator(),
                    footerLink("FAQ"), footerSeparator(),
                    footerLink("Lists"), footerSeparator(),
                    footerLink("API"), footerSeparator(),
                    footerLink("Security"), footerSeparator(),
                    footerLink("Legal"), footerSeparator(),
                    footerLink("Apply to YC"), footerSeparator(),
                    footerLink("Contact")
                ),
                div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(6))(
                    span().font(Verdana).fontSize(S::pt(10)).color(muted)(text("Search:")),
                    div(S::px(160), S::px(18), white).borderColor(rgb(118, 118, 118)).borderWidth(S::px(1))()
                )
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
