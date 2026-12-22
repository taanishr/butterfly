#include "node_builder.hpp"

namespace gui {
    Div div() {
        return Div{currentRuntime->create(BF_ELEMENT_DIV)};
    }

    Div div(Size width, Size height, simd_float4 color) {
        return div().width(width).height(height).backgroundColor(color);
    }

    Div span() {
        return div().display(Display::Inline);
    }

    Text text(const std::string& text) {
        return Text{currentRuntime->create(BF_ELEMENT_TEXT)}.text(text);
    }

    Image image(const std::string& path, Size width, Size height) {
        return Image{currentRuntime->create(BF_ELEMENT_IMAGE)}.source(path).width(width).height(height);
    }

    Svg svg(const std::string& path, Size width, Size height) {
        return Svg{currentRuntime->create(BF_ELEMENT_SVG)}.source(path).width(width).height(height);
    }
}
