#pragma once

#include "gui/server/channels.hpp"
#include "protocol/messages.hpp"
#include <cstdint>
#include <type_traits>

namespace Inspector {
    tree::WriteResult apply(const messages::Write& write);

    struct Node {
        uint64_t id;

        template <typename... Values>
        Node& set(Property property, const Values&... values) {
            apply(messages::SetProperty{messages::Known{id}, property, {operand(values)...}});
            return *this;
        }

        template <typename... Children>
        Node& operator()(const Children&... children) {
            (apply(messages::Append{messages::Known{id}, messages::Known{children.id}}), ...);
            return *this;
        }

    private:
        template <typename Value>
        static messages::Operand operand(const Value& value) {
            if constexpr (std::is_enum_v<Value>) {
                return static_cast<int64_t>(value);
            } else {
                return value;
            }
        }
    };

    Node create(ElementKind kind);
}
