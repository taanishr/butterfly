# Butterfly - A declarative, GPU-rendered UI library

## Synopsis:

Butterfly is a declarative, GPU-rendered UI library that aims to implement a *useful enough* subset of the the HTML/CSS standard.  The library itself loosely follows the CSS spec (it is a pain to read).

Butterfly is largely written in C++, with a few Swift bindings. It currently only supports MacOS, as it relies on Metal as its graphics api.

*Currently, there is support for:*

Four semantic elements:
- SVGs
- Images
- Divs
- Text (inline; span esque)
  
These display modes:
- Flexbox
- Grid
- Div
- Inline

These positioning mode:
- Static
- Relative
- Absolute
- Fixed
- Sticky

Many many many borders:
- Solid/double/dashed/dotted
- Rounded/elliptical borders

Three primary transforms:
- Scale/rotate/position

*A lot* of sizing operations:
- Px
- Pt
- Fr
- Percent
- Auto
- Aspect Ratio sizing
- And more...

Colors and opacity

Box shadows

Super smooth text, unicode support, bidi support

And a much more (with more to come too).

The declarative syntax is inspired by React. Here's an example counter in C++:

```cpp
#include <butterfly.hpp>
#include <format>

void index() {
    using namespace gui;

    auto label = text("clicked 0 times");

    div(Size::percent(1), Size::percent(1), simd_float4{0.06, 0.07, 0.10, 1})
        .display(Display::Flex)
        .alignItems(AlignItems::Center)
        .justifyContent(JustifyContent::Center)
    (
        div()
            .padding(Size::px(20))
            .cornerRadius(Size::px(12))
            .backgroundColor(simd_float4{0.44, 0.91, 0.80, 1})
            .font("/System/Library/Fonts/Supplemental/Arial.ttf")
            .fontSize(Size::pt(18))
            .color(simd_float4{0.08, 0.09, 0.11, 1})
            .addEventListener(EventType::Click, [label, count = 0](auto&, Event&) mutable {
                label.text(std::format("clicked {} times", ++count));
            })
        (
            label
        )
    );
}

int main() {
    butterfly::run(index);
}
```

Here's the same counter using the experimental ts binding (and react-reconciler):

```tsx
import { render } from "butterfly";
import { useState } from "react";

function Counter() {
    const [count, setCount] = useState(0);

    return (
        <div
            width="100%"
            height="100%"
            backgroundColor="#0f1219"
            display="flex"
            alignItems="center"
            justifyContent="center"
        >
            <div
                padding={20}
                cornerRadius={12}
                backgroundColor="#70e8cc"
                font="/System/Library/Fonts/Supplemental/Arial.ttf"
                fontSize="18pt"
                color="#14171c"
                onClick={() => setCount((count) => count + 1)}
            >
                {`clicked ${count} times`}
            </div>
        </div>
    );
}

render(<Counter />);
```

For something bigger, the same settings page is written in both: [C++](bindings/cpp/examples/settings.cpp) and [TypeScript](bindings/js/examples/settings.tsx).

## Building
I can tell you about every line of code in this codebase; except the CMake and build scripts. Those are totally vibe slopped. That being said, I've vibe slopped a few useful build scripts:

| Commands        | Description               |
| --------------- | --------------------------|
| `ship run`      | runs last compiled source |
| `ship build`    | builds                    |
| `ship buildrun` | builds and runs           |

Each takes an optional example name from `bindings/cpp/examples`, e.g. `ship buildrun settings`. The default is `layout_test_scenes`.

Useful flags: \
`--debug-ui`: enables an inspect element esque debugger that looks sweet.

The ts bindings can use it too. Build the library with the inspector, then set `BUTTERFLY_DEBUG_UI=1`:

```sh
scripts/ship.sh --debug-ui library
cd bindings/js && BUTTERFLY_DEBUG_UI=1 npm run settings
```

## Examples
Here's a few test harnesses I've had Claude build while testing features:

### The Debug Inspector
This is a really cool example that stressed a lot of the layout features in my library and has paid dividends in helping me debug

<img width="571" height="713" alt="image" src="https://github.com/user-attachments/assets/e9beb1f6-0c1b-4662-b8cd-c2b0c90c5836" />

### Box Shadows
<img width="1469" height="836" alt="image" src="https://github.com/user-attachments/assets/fb12bb6c-d512-4194-9bce-38bb9bb2b7e7" />

### Transforms
<img width="1461" height="840" alt="image" src="https://github.com/user-attachments/assets/6aae8fc1-d4fa-4778-8b4c-fe9ed1edaa93" />

### Borders
<img width="1464" height="843" alt="image" src="https://github.com/user-attachments/assets/94353f3d-1d2d-43be-b3d2-02c92c09502c" />

### Scene I let it have fun with
*I let Claude choose whatever it wanted to built; it built a record collection. I don't know why. I wonder how DJ Shadow got in the training dataset*
<img width="1469" height="842" alt="image" src="https://github.com/user-attachments/assets/ba4ce770-0bee-446d-9222-1051ee4934bf" />

### The Wikipedia Clone
<img width="1109" height="874" alt="Screenshot 2026-09-24 at 8 48 34 PM" src="https://github.com/user-attachments/assets/b4f37158-a11a-4bed-a588-bf854a18809b" />

# Future Work
I hope to add an animation subsystem too (lots of work), clean up some of the file structure, clean up some of my style conventions, and add more semantic elements. I also hope to release a series of blogs detailing the development process and some of the architectural decisions I made over time. This has been in the works for more than a year at this point (a year and two months).
