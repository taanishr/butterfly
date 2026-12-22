#include "inspector_runtime.hpp"
#include "gui/rendering/renderer.hpp"
#include "gui/server/interpreter.hpp"

namespace Inspector {
    tree::WriteResult apply(const messages::Write& write) {
        auto& renderer = Renderer::active();
        return tree::interpret(renderer.ctx, renderer.rootTree, {write}).front();
    }

    Node create(ElementKind kind) {
        return Node{std::get<uint64_t>(apply(messages::Create{kind, messages::Unknown{0}}))};
    }
}
