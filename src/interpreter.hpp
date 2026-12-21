#pragma once

#include "operation.hpp"
#include "render_tree.hpp"
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace tree {
    std::unordered_map<uint64_t, uint64_t> interpret(UIContext& ctx, RenderTree& tree, const std::vector<operations::Operation>& ops);
}
