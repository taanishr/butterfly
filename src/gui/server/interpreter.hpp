#pragma once

#include "protocol/messages.hpp"
#include "gui/tree/render_tree.hpp"
#include <cstdint>
#include <variant>
#include <vector>

namespace tree {
    std::vector<WriteResult> interpret(UIContext& ctx, RenderTree& tree, const std::vector<messages::Write>& writes);
}
