#include "runtime.hpp"

namespace gui {
    std::shared_ptr<Node> Runtime::create(BFElementKind kind) {
        auto node = std::make_shared<Node>(bf_create(connection, kind));
        bf_append(connection, {BF_NODE_KNOWN, 0}, node->id);
        created.push_back(node);
        return node;
    }

    void Runtime::publish() {
        const auto ids = bf_publish_writes(connection);
        for (size_t i = 0; i < ids.count; ++i) {
            created[i]->id = {BF_NODE_KNOWN, ids.ids[i]};
        }
        created.clear();
    }
}
