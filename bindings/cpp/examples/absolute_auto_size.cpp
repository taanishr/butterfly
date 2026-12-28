#include <butterfly.hpp>

void index() {
    using gui::div;
    using S = gui::Size;
    using gui::Position;

    const simd_float4 background{0.059, 0.071, 0.090, 1.0};
    const simd_float4 cyan{0.090, 0.722, 0.831, 1.0};
    const simd_float4 pink{0.910, 0.243, 0.549, 1.0};

    div(S::percent(1.0), S::percent(1.0), background)
        .position(Position::Relative)
    (
        div(S::autoSize(), S::autoSize(), cyan)
            .position(Position::Absolute)
            .left(S::px(120))
            .top(S::px(80))
            .padding(S::px(20))
        (
            div(S::px(180), S::px(80), pink)()
        )
    );
}

int main() {
    butterfly::run(index);
}
