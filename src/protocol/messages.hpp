#pragma once

#include "common/events.hpp"
#include "common/size.hpp"
#include "protocol.hpp"
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace messages {
    // global id; used to reference items across batches once set by the gui thread
    struct Known {
        uint64_t id;
    };

    // local id; used to reference items in the same batch
    struct Unknown {
        uint64_t id;
    };

    using NodeID = std::variant<Known, Unknown>;
    using Operand = std::variant<int64_t, double, style::Size, std::string>;

    struct Create {
        ElementKind kind;
        Unknown local;
    };

    struct SetProperty {
        NodeID node;
        Property property;
        std::vector<Operand> operands;
    };

    struct Unset {
        NodeID node;
        Property property;
    };

    struct Append {
        NodeID parent;
        NodeID child;
    };

    struct Insert {
        NodeID position;
        NodeID child;
    };

    struct Remove {
        NodeID node;
    };

    struct Listen {
        NodeID node;
        gui::EventType type;
    };

    struct Read {
        NodeID node;
        Property property;
    };

    struct EOS {};

    struct Created {
        Known node;
    };

    struct Value {
        std::vector<Operand> operands;
    };

    struct Applied {};

    struct Failed {
        Failure reason;
    };

    struct Event {
        gui::EventType type;
        std::vector<Known> candidates;
        gui::EventPayload payload;
    };

    using Write = std::variant<Create, SetProperty, Unset, Append, Insert, Remove, Listen>;
    using Ack = std::variant<Created, Value, Applied, Failed>;
    using Message = std::variant<Write, Read, EOS, Ack, Event>;
}
