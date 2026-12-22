#include <butterfly.hpp>
#include <string>

auto index() -> void {
    using gui::div;
    using gui::image;
    using gui::span;
    using gui::svg;
    using gui::text;
    using S = gui::Size;
    using gui::Display;
    using gui::FlexDirection;
    using gui::AlignItems;
    using gui::JustifyContent;
    using gui::Position;

    constexpr auto rgb = [](int r, int g, int b, float a = 1.0f) {
        return simd_float4{r / 255.0f, g / 255.0f, b / 255.0f, a};
    };

    const auto paper    = rgb(255, 255, 255);
    const auto chrome   = rgb(248, 249, 250);
    const auto rule     = rgb(162, 169, 177);
    const auto softRule = rgb(234, 236, 240);
    const auto ink      = rgb(32, 33, 34);
    const auto muted    = rgb(84, 89, 93);
    const auto link     = rgb(51, 102, 204);
    const auto visited  = rgb(121, 92, 161);
    const auto infobox  = rgb(248, 249, 250);
    const auto taxon    = rgb(211, 211, 211);
    const auto clear    = rgb(0, 0, 0, 0.0f);

    const std::string Sans     = "/System/Library/Fonts/Helvetica.ttc";
    const std::string SansBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
    const std::string Serif    = "/System/Library/Fonts/Supplemental/Georgia.ttf";
    constexpr auto A = "/Users/treja/projects/gui/assets/clones/";
    constexpr auto butterflyPath = "/Users/treja/projects/gui/assets/butterfly.png";

    auto body = [&](const char* s) { return span().font(Sans).fontSize(S::pt(11)).color(ink).lineHeight(1.6)(text(s)); };
    auto a    = [&](const char* s) { return span().font(Sans).fontSize(S::pt(11)).color(link).lineHeight(1.6)(text(s)); };
    auto sup  = [&](const char* s) { return span().font(Sans).fontSize(S::pt(7.5)).color(link)(text(s)); };

    auto heading = [&](const char* title) {
        return div().width(S::percent(1.0)).marginTop(S::px(22)).marginBottom(S::px(8))
            .paddingBottom(S::px(3))
            .borderColor(rule).borderBottomWidth(S::px(1))
        (
            span().font(Serif).fontSize(S::pt(17)).color(ink)(text(title))
        );
    };

    auto tocItem = [&](const char* label, bool active, int indent = 0) {
        return div().paddingLeft(S::px(indent * 14))(
            span().font(active ? SansBold : Sans).fontSize(S::pt(10)).color(active ? ink : link)(text(label))
        );
    };

    auto tab = [&](const char* label, bool active) {
        return div()
            .height(S::px(38))
            .paddingLeft(S::px(8)).paddingRight(S::px(8))
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .position(Position::Relative)
        (
            span().font(Sans).fontSize(S::pt(10.5)).color(active ? ink : link)(text(label)),
            div(S::percent(1.0), S::px(2), active ? ink : clear)
                .position(Position::Absolute).bottom(S::px(0)).left(S::px(0))()
        );
    };

    auto infoRow = [&](const char* k, const char* v, bool italic = false) {
        return div().width(S::percent(1.0)).display(Display::Flex).alignItems(AlignItems::Center)
            .paddingTop(S::px(1)).paddingBottom(S::px(1))
        (
            div().width(S::px(80)).flexShrink(S::px(0))(
                span().font(SansBold).fontSize(S::pt(9)).color(ink)(text(k))
            ),
            span().font(Sans).fontSize(S::pt(9)).color(italic ? ink : link)(text(v))
        );
    };

    auto taxonHeader = [&](const char* label) {
        return div(S::percent(1.0), S::autoSize(), taxon)
            .paddingTop(S::px(3)).paddingBottom(S::px(3))
            .display(Display::Flex).justifyContent(JustifyContent::Center)
        (
            span().font(SansBold).fontSize(S::pt(9.5)).color(ink)(text(label))
        );
    };

    div(S::percent(1.0), S::percent(1.0), paper)
        .overflow(gui::Overflow::Scroll)
    (
        div(S::percent(1.0), S::px(50), paper)
            .position(Position::Sticky)
            .top(S::px(0))
            .zIndex(10)
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .justifyContent(JustifyContent::SpaceBetween)
            .paddingLeft(S::px(16)).paddingRight(S::px(16))
            .borderColor(softRule).borderBottomWidth(S::px(1))
        (
            div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(14))(
                div().display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(3)).width(S::px(16))(
                    div(S::percent(1.0), S::px(2), ink)(),
                    div(S::percent(1.0), S::px(2), ink)(),
                    div(S::percent(1.0), S::px(2), ink)()
                ),
                div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(8))(
                    div(S::px(36), S::px(36), rgb(230, 232, 235)).cornerRadius(S::px(18))
                        .display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::Center)
                    (
                        span().font(Serif).fontSize(S::pt(20)).color(ink)(text("W"))
                    ),
                    div().display(Display::Flex).flexDirection(FlexDirection::Col)(
                        span().font(Serif).fontSize(S::pt(15)).color(ink)(text("WIKIPEDIA")),
                        span().font(Serif).fontSize(S::pt(7.5)).color(ink)(text("The Free Encyclopedia"))
                    )
                ),
                div(S::px(300), S::px(32), paper)
                    .cornerRadius(S::px(2))
                    .borderColor(rule).borderWidth(S::px(1))
                    .display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(8))
                    .paddingLeft(S::px(8))
                    .marginLeft(S::px(10))
                (
                    svg(std::string(A) + "wiki-search.svg", S::px(14), S::px(14)),
                    span().font(Sans).fontSize(S::pt(10.5)).color(muted).flexGrow(S::px(1))(text("Search Wikipedia")),
                    div(S::autoSize(), S::percent(1.0), chrome)
                        .paddingLeft(S::px(12)).paddingRight(S::px(12))
                        .borderColor(rule).borderLeftWidth(S::px(1))
                        .display(Display::Flex).alignItems(AlignItems::Center)
                    (
                        span().font(Sans).fontSize(S::pt(10.5)).color(ink)(text("Search"))
                    )
                )
            ),
            div().display(Display::Flex).alignItems(AlignItems::Center).flexGap(S::px(14))(
                span().font(Sans).fontSize(S::pt(10.5)).color(link)(text("Donate")),
                span().font(Sans).fontSize(S::pt(10.5)).color(link)(text("Create account")),
                span().font(Sans).fontSize(S::pt(10.5)).color(link)(text("Log in")),
                span().font(Sans).fontSize(S::pt(10.5)).color(muted)(text("···"))
            )
        ),

        div()
            .width(S::percent(1.0))
            .display(Display::Grid)
            .gridTemplateColumns({S::px(180), S::fr(1)})
            .gridColumnGap(S::px(20))
            .paddingLeft(S::px(16)).paddingRight(S::px(16))
            .paddingTop(S::px(16))
        (
            div().display(Display::Flex).flexDirection(FlexDirection::Col).flexGap(S::px(9)).paddingTop(S::px(48))(
                div().display(Display::Flex).alignItems(AlignItems::Center).justifyContent(JustifyContent::SpaceBetween).paddingBottom(S::px(6))(
                    span().font(SansBold).fontSize(S::pt(10.5)).color(ink)(text("Contents")),
                    span().font(Sans).fontSize(S::pt(9)).color(link)(text("hide"))
                ),
                tocItem("(Top)", true),
                tocItem("Etymology", false),
                tocItem("Distribution and diversity", false),
                tocItem("Phylogeny and evolution", false),
                tocItem("Life cycle", false),
                tocItem("Egg", false, 1),
                tocItem("Larva", false, 1),
                tocItem("Pupa", false, 1),
                tocItem("Adult", false, 1),
                tocItem("Ecology", false),
                tocItem("Behaviour", false),
                tocItem("In culture", false),
                tocItem("See also", false),
                tocItem("References", false)
            ),

            div().display(Display::Flex).flexDirection(FlexDirection::Col)(
                div().width(S::percent(1.0)).paddingBottom(S::px(4))
                    .borderColor(rule).borderBottomWidth(S::px(1))
                (
                    span().font(Serif).fontSize(S::pt(25)).color(ink)(text("Butterfly"))
                ),
                div().width(S::percent(1.0)).display(Display::Flex).justifyContent(JustifyContent::SpaceBetween)(
                    div().display(Display::Flex)(
                        tab("Article", true), tab("Talk", false)
                    ),
                    div().display(Display::Flex)(
                        tab("Read", true), tab("Edit", false), tab("View history", false), tab("Tools ▾", false)
                    )
                ),
                div().marginTop(S::px(12)).marginBottom(S::px(12))(
                    span().font(Sans).fontSize(S::pt(9.5)).color(muted)(text("From Wikipedia, the free encyclopedia"))
                ),

                div().width(S::percent(1.0)).display(Display::Flex).flexGap(S::px(20))(
                    div().flexGrow(S::px(1)).minWidth(S::px(200))(
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("For other uses, see "), a("Butterfly (disambiguation)"), body(".")
                        ),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            span().font(SansBold).fontSize(S::pt(11)).color(ink).lineHeight(1.6)(text("Butterflies")),
                            body(" are winged "), a("insects"), body(" from the "), a("lepidopteran"),
                            body(" suborder "), a("Rhopalocera"),
                            body(", characterized by large, often brightly coloured wings that often fold together when at rest, and a conspicuous, fluttering flight. The oldest butterfly fossils have been dated to the "),
                            a("Paleocene"), body(", about 56 million years ago, though molecular evidence suggests that they may have originated in the "),
                            a("Late Cretaceous"), body(".")
                        ),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("Butterflies have a four-stage "), a("life cycle"), body(", and like other "), a("holometabolous"),
                            body(" insects they undergo complete "), a("metamorphosis"),
                            body(". Winged adults lay eggs on the food plant on which their "), a("larvae"),
                            body(", known as "), a("caterpillars"), body(", will feed. The caterpillars grow, sometimes very rapidly, and when fully developed, "),
                            a("pupate"), body(" in a "), a("chrysalis"),
                            body(". When metamorphosis is complete, the pupal skin splits, the adult insect climbs out, expands its wings to dry, and flies off."), sup("[1]")
                        ),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("Some butterflies, especially in the tropics, have several generations in a year, while others have a single generation, and a few in cold locations may take several years to pass through their entire life cycle. Butterflies are often "),
                            a("polymorphic"), body(", and many species make use of "), a("camouflage"), body(", "), a("mimicry"),
                            body(", and "), a("aposematism"), body(" to evade their predators."), sup("[2]")
                        ),

                        heading("Etymology"),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("The "), a("Oxford English Dictionary"),
                            body(" derives the word straightforwardly from "), a("Old English"),
                            span().font(Sans).fontSize(S::pt(11)).color(ink).lineHeight(1.6)(text(" butorflēoge")),
                            body(", butter-fly; similar names in Old Dutch and Old High German show that the name is ancient, but modern Dutch and German use different words ("),
                            span().font(Sans).fontSize(S::pt(11)).color(ink)(text("vlinder")), body(" and "),
                            span().font(Sans).fontSize(S::pt(11)).color(ink)(text("Schmetterling")),
                            body("). Butterflies were thought to steal milk and butter, or that they fly around in fields during the spring, when the grass is green and the butter is yellow."), sup("[3]")
                        ),

                        heading("Distribution and diversity"),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("Butterflies are distributed worldwide except "), a("Antarctica"),
                            body(", totalling some 18,500 species. Of these, 775 are "), a("Nearctic"),
                            body("; 7,700 "), a("Neotropical"), body("; 1,575 "), a("Palearctic"), body("; 3,650 "), a("Afrotropical"),
                            body("; and 4,800 are distributed across the combined "), a("Oriental"), body(" and "), a("Australian/Oceania"),
                            body(" regions."), sup("[4]"),
                            body(" The "), a("monarch butterfly"),
                            body(" is native to the Americas, but in the nineteenth century or before, spread across the world, and is now found in Australia, New Zealand, other parts of Oceania, and the Iberian Peninsula.")
                        ),

                        heading("Phylogeny and evolution"),
                        div().width(S::percent(1.0)).marginBottom(S::px(12))(
                            body("The earliest "), a("Lepidoptera"), body(" fossils date to the "), a("Triassic"), body("–"), a("Jurassic"),
                            body(" boundary, around 200 million years ago."), sup("[5]"),
                            body(" Butterflies evolved from "), a("moths"),
                            body(", so while the butterflies are "), a("monophyletic"),
                            body(" (forming a single clade), the moths are not. The oldest known butterfly is "),
                            span().font(Sans).fontSize(S::pt(11)).color(link)(text("Protocoeliades kristenseni")),
                            body(" from the Palaeocene aged "), a("Fur Formation"), body(" of Denmark, approximately 55 million years old.")
                        )
                    ),

                    div(S::px(264), S::autoSize(), infobox)
                        .flexShrink(S::px(0))
                        .alignSelf(gui::AlignSelf::FlexStart)
                        .borderColor(rgb(162, 169, 177)).borderWidth(S::px(1))
                        .padding(S::px(4))
                        .display(Display::Flex)
                        .flexDirection(FlexDirection::Col)
                        .flexGap(S::px(4))
                    (
                        div(S::percent(1.0), S::autoSize(), rgb(211, 211, 211))
                            .paddingTop(S::px(5)).paddingBottom(S::px(5))
                            .display(Display::Flex).flexDirection(FlexDirection::Col).alignItems(AlignItems::Center)
                        (
                            span().font(SansBold).fontSize(S::pt(12)).color(ink)(text("Butterflies")),
                            span().font(Sans).fontSize(S::pt(8)).color(ink)(text("Temporal range: Paleocene–present"))
                        ),
                        image(butterflyPath, S::percent(1.0), S::autoSize()).aspectRatio(1, 1),
                        div().width(S::percent(1.0)).display(Display::Flex).justifyContent(JustifyContent::Center).paddingBottom(S::px(4))(
                            span().font(Sans).fontSize(S::pt(8.5)).color(ink)(text("A Peacock butterfly, Aglais io"))
                        ),
                        taxonHeader("Scientific classification"),
                        div().width(S::percent(1.0)).display(Display::Flex).flexDirection(FlexDirection::Col).paddingLeft(S::px(4))(
                            infoRow("Kingdom:", "Animalia"),
                            infoRow("Phylum:", "Arthropoda"),
                            infoRow("Class:", "Insecta"),
                            infoRow("Order:", "Lepidoptera"),
                            infoRow("Suborder:", "Rhopalocera", true)
                        ),
                        taxonHeader("Superfamilies"),
                        div().width(S::percent(1.0)).display(Display::Flex).flexDirection(FlexDirection::Col).alignItems(AlignItems::Center).flexGap(S::px(2)).paddingTop(S::px(2)).paddingBottom(S::px(4))(
                            span().font(Sans).fontSize(S::pt(9)).color(link)(text("Hedyloidea")),
                            span().font(Sans).fontSize(S::pt(9)).color(link)(text("Hesperioidea")),
                            span().font(Sans).fontSize(S::pt(9)).color(visited)(text("Papilionoidea"))
                        )
                    )
                ),

                div(S::percent(1.0), S::px(64), clear)()
            )
        )
    );
}

int main() {
    butterfly::run(index);
}
