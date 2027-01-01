//
//  events.hpp
//  gui
//
//  Created by Taanish Reja on 8/23/25.
//

#pragma once
#include <variant>
#include "common/events.hpp"
#include "gui/platform/macos/metal_imports.hpp"
#include "gui/layout/layout.hpp"

namespace gui {
    
template <typename U>
struct HitTestContext {
    const layout::Finalized<U>& finalized;
    const layout::LayoutState& layout;
};

}
