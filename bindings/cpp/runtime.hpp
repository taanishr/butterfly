#pragma once

#include <butterfly.h>
#include <memory>
#include <vector>

namespace gui {
    struct Node {
        BFNodeId id;
    };

    struct Runtime {
        std::shared_ptr<Node> create(BFElementKind kind);
        void publish();

        BFRuntime* connection;
        std::vector<std::shared_ptr<Node>> created;
    };

    inline Runtime* currentRuntime = nullptr;
}
