#pragma once

#include "types.hpp"
#include <butterfly.h>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace gui {
    struct Node;

    using EventHandler = std::function<void(const std::shared_ptr<Node>&, Event&)>;

    struct Node {
        BFNodeId id;
        std::unordered_map<EventType, std::vector<EventHandler>> handlers;
    };

    struct Runtime {
        std::shared_ptr<Node> create(BFElementKind kind);
        void publish();
        void dispatch(const BFEvent& received);

        BFRuntime* connection;
        std::vector<std::shared_ptr<Node>> created;
        std::unordered_map<uint64_t, std::shared_ptr<Node>> nodes;
    };

    inline Runtime* currentRuntime = nullptr;
}
