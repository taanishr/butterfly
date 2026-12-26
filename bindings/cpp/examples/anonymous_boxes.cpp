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
    using gui::Event;
    using gui::EventType;

    const std::string Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";

    const simd_float4 labelColor{0.70, 0.73, 0.80, 1.0};
    const simd_float4 rowColor{0.15, 0.16, 0.20, 1.0};
    const simd_float4 itemColor{0.08, 0.72, 0.86, 1.0};
    const simd_float4 textColor{0.96, 0.97, 1.0, 1.0};

    auto label = [&](const std::string& value) {
        return span().font(Arial).fontSize(S::pt(12)).color(labelColor)(text(value));
    };

    auto row = [&]() {
        return div(S::autoSize(), S::autoSize(), rowColor)
            .display(Display::Flex)
            .alignItems(AlignItems::Center)
            .flexGap(S::px(16))
            .padding(S::px(10))
            .font(Arial)
            .fontSize(S::pt(14))
            .color(textColor);
    };

    auto appendRow = row();
    appendRow.addEventListener(EventType::MouseDown, [appendRow](auto&, Event&) mutable {
        appendRow(text(" again"));
    });

    auto displayRow = row().display(Display::Block);
    displayRow.addEventListener(EventType::MouseDown, [displayRow, isFlex = false](auto&, Event&) mutable {
        isFlex = !isFlex;
        displayRow.display(isFlex ? Display::Flex : Display::Block);
    });

    auto removeRow = row().display(Display::Block);
    auto removedItem = div(S::px(24), S::px(24), itemColor);
    removeRow.addEventListener(EventType::MouseDown, [removedItem, removed = false](auto&, Event&) mutable {
        if (!removed) {
            removedItem.remove();
            removed = true;
        }
    });

    auto whitespaceRow = row();
    auto whitespaceText = text(" ");
    whitespaceRow.addEventListener(EventType::MouseDown, [whitespaceText, isVisible = false](auto&, Event&) mutable {
        isVisible = !isVisible;
        whitespaceText.text(isVisible ? "hi" : " ");
    });

    auto hiddenRow = row().display(Display::Block);
    auto hiddenItem = div(S::px(24), S::px(24), itemColor).display(Display::None);
    hiddenRow.addEventListener(EventType::MouseDown, [hiddenItem, isVisible = false](auto&, Event&) mutable {
        isVisible = !isVisible;
        hiddenItem.display(isVisible ? Display::Block : Display::None);
    });

    auto absoluteRow = row().display(Display::Block).position(Position::Relative);
    auto absoluteItem = div(S::px(12), S::px(12), itemColor)
        .position(Position::Absolute)
        .right(S::px(4))
        .top(S::px(4));
    absoluteRow.addEventListener(EventType::MouseDown, [absoluteItem, isStatic = false](auto&, Event&) mutable {
        isStatic = !isStatic;
        absoluteItem.position(isStatic ? Position::Static : Position::Absolute);
    });

    auto insertRow = row().display(Display::Block);
    auto insertPosition = text("world");
    insertRow.addEventListener(EventType::MouseDown, [insertPosition](auto&, Event&) {
        bf_insert(gui::currentRuntime->connection, insertPosition.node->id, text("hello ").node->id);
    });

    auto absoluteSpanRow = row().display(Display::Block).position(Position::Relative).width(S::px(360));
    auto absoluteSpan = span()
        .backgroundColor(itemColor)
        .position(Position::Absolute)
        .left(S::px(200))
        .top(S::px(4))
        .width(S::px(100));
    absoluteSpanRow.addEventListener(EventType::MouseDown, [absoluteSpan, isStatic = false](auto&, Event&) mutable {
        isStatic = !isStatic;
        absoluteSpan.position(isStatic ? Position::Static : Position::Absolute);
    });

    auto blocksRow = row().display(Display::Block);
    auto toggledBlock = div(S::px(24), S::px(24), simd_float4{0.96, 0.30, 0.46, 1.0});
    blocksRow.addEventListener(EventType::MouseDown, [toggledBlock, isVisible = true](auto&, Event&) mutable {
        isVisible = !isVisible;
        toggledBlock.display(isVisible ? Display::Block : Display::None);
    });

    div(S::percent(1.0), S::percent(1.0), simd_float4{0.06, 0.07, 0.09, 1.0})
        .overflow(gui::Overflow::Scroll)
    (div()
        .display(Display::Flex)
        .flexDirection(FlexDirection::Col)
        .alignItems(AlignItems::FlexStart)
        .padding(S::px(48))
        .flexGap(S::px(12))
    (
        label("CONSECUTIVE TEXT — ONE ITEM, NO GAP BETWEEN \"Hello\" AND \"world\""),
        row()(text("Hello "), text("world")),

        label("TEXT, DIV, TEXT — TWO TEXT ITEMS AROUND THE DIV"),
        row()(text("left"), div(S::px(24), S::px(24), itemColor), text("right")),

        label("TEXT, ABSPOS, TEXT — TWO ITEMS (ABSPOS BREAKS THE RUN)"),
        row().position(Position::Relative)(
            text("before"),
            div(S::px(12), S::px(12), simd_float4{0.96, 0.30, 0.46, 1.0})
                .position(Position::Absolute)
                .right(S::px(4))
                .top(S::px(4)),
            text("after")
        ),

        label("DIV, WHITESPACE, DIV — ONE 16PX GAP (WHITESPACE RUN NOT RENDERED)"),
        row()(div(S::px(24), S::px(24), itemColor), text("   "), div(S::px(24), S::px(24), itemColor)),

        label("GRID: \"a\" \"b\" DIV \"c\" — THREE CELLS: \"ab\", DIV, \"c\""),
        div(S::px(360), S::autoSize(), rowColor)
            .display(Display::Grid)
            .gridTemplateColumns({S::fr(1.0), S::fr(1.0), S::fr(1.0)})
            .gridColumnGap(S::px(10))
            .padding(S::px(10))
            .font(Arial)
            .fontSize(S::pt(14))
            .color(textColor)
        (
            text("a"),
            text("b"),
            div(S::px(24), S::px(24), itemColor),
            text("c")
        ),

        label("FLEX: TEXT, SPAN, TEXT — THREE ITEMS"),
        row()(text("one "), span()(text("two")), text(" three")),

        label("BLOCK: SAME CHILDREN — ONE LINE, NO ANONYMOUS BOXES"),
        row().display(Display::Block)(text("one "), span()(text("two")), text(" three")),

        label("CLICK TO APPEND \" again\" — ABSORBED INTO THE SAME ITEM, NO 16PX GAP"),
        appendRow(text("hello")),

        label("CLICK TO TOGGLE BLOCK / FLEX — BLOCK: \"one two\" ABOVE THE DIV, FLEX: THREE ITEMS"),
        displayRow(text("one "), span()(text("two")), div(S::px(24), S::px(24), itemColor)),

        label("CLICK TO REMOVE THE DIV — THREE LINES BECOME ONE"),
        removeRow(text("before "), removedItem, text("after")),

        label("CLICK TO TOGGLE \" \" / \"hi\" — \"hi\" APPEARS AS ITS OWN ITEM"),
        whitespaceRow(div(S::px(24), S::px(24), itemColor), whitespaceText, div(S::px(24), S::px(24), itemColor)),

        label("BLOCK: HIDDEN DIV BETWEEN TEXT — ONE LINE, CLICK TO SHOW THE DIV: THREE LINES"),
        hiddenRow(text("before "), hiddenItem, text("after")),

        label("BLOCK: ABSPOS BETWEEN TEXT — ONE LINE, CLICK TO MAKE IT STATIC: THREE LINES"),
        absoluteRow(text("before "), absoluteItem, text("after")),

        label("CLICK TO INSERT \"hello \" BEFORE \"world\" — SAME LINE, ABOVE THE DIV"),
        insertRow(insertPosition, div(S::px(24), S::px(24), itemColor)),

        label("BLOCK: ABSPOS SPAN — 100PX WIDE AT LEFT 200, CLICK TO MAKE IT STATIC: BACK IN THE LINE"),
        absoluteSpanRow(text("before "), absoluteSpan(text("span")), text(" after")),

        label("BLOCK: TWO DIVS, NO TEXT — CLICK TO HIDE / SHOW THE PINK ONE"),
        blocksRow(div(S::px(24), S::px(24), itemColor), toggledBlock)
    ));
}

int main() {
    butterfly::run(index);
}
