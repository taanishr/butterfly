#include "butterfly.h"
#include "common/overloaded.hpp"
#include "protocol/framing.hpp"
#include "protocol/messages.hpp"

namespace {
    messages::NodeID toCpp(const BFNodeId& node) {
        switch (node.tag) {
            case BF_NODE_KNOWN: {
                return messages::Known{node.id};
            }
            case BF_NODE_UNKNOWN: {
                return messages::Unknown{node.id};
            }
        }
        std::unreachable();
    }

    messages::Operand toCpp(const BFOperand& operand) {
        switch (operand.tag) {
            case BF_OPERAND_INTEGER: {
                return operand.integer;
            }
            case BF_OPERAND_FLOAT: {
                return operand.floating;
            }
            case BF_OPERAND_SIZE: {
                style::Size size;
                size.value = operand.size.value;
                size.unit = static_cast<style::Unit>(operand.size.unit);
                return size;
            }
            case BF_OPERAND_STRING: {
                return std::string{operand.string};
            }
        }
        std::unreachable();
    }

    BFNodeId toC(const messages::NodeID& node) {
        return std::visit(Overloaded{
            [](const messages::Known& known) {
                return BFNodeId{.tag = BF_NODE_KNOWN, .id = known.id};
            },
            [](const messages::Unknown& unknown) {
                return BFNodeId{.tag = BF_NODE_UNKNOWN, .id = unknown.id};
            }
        }, node);
    }

    BFOperand toC(const messages::Operand& operand) {
        return std::visit(Overloaded{
            [](int64_t integer) {
                return BFOperand{.tag = BF_OPERAND_INTEGER, .integer = integer};
            },
            [](double floating) {
                return BFOperand{.tag = BF_OPERAND_FLOAT, .floating = floating};
            },
            [](const style::Size& size) {
                return BFOperand{.tag = BF_OPERAND_SIZE, .size = {size.value, static_cast<BFUnit>(size.unit)}};
            },
            [](const std::string& string) {
                return BFOperand{.tag = BF_OPERAND_STRING, .string = string.c_str()};
            }
        }, operand);
    }
}

struct BFRuntime {
    transport::ConnectionManager& connections;
    transport::ConnectionID connection;
    std::vector<messages::Write> pendingWrites;
    std::vector<uint64_t> createdIds;
    std::vector<messages::Operand> readValue;
    std::vector<BFOperand> readOperands;
    uint64_t nextLocalId{0};
    uint32_t nextFrameId{0};
};

BFNodeId bf_create(BFRuntime* runtime, BFElementKind kind) {
    const messages::Unknown local{runtime->nextLocalId++};
    runtime->pendingWrites.push_back(messages::Create{static_cast<ElementKind>(kind), local});
    return toC(local);
}

void bf_set_property(BFRuntime* runtime, BFNodeId node, BFPropertyId property, const BFOperand* operands, size_t count) {
    std::vector<messages::Operand> converted;
    converted.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        converted.push_back(toCpp(operands[i]));
    }
    runtime->pendingWrites.push_back(messages::SetProperty{toCpp(node), static_cast<Property>(property), std::move(converted)});
}

void bf_unset(BFRuntime* runtime, BFNodeId node, BFPropertyId property) {
    runtime->pendingWrites.push_back(messages::Unset{toCpp(node), static_cast<Property>(property)});
}

void bf_append(BFRuntime* runtime, BFNodeId parent, BFNodeId child) {
    runtime->pendingWrites.push_back(messages::Append{toCpp(parent), toCpp(child)});
}

void bf_insert(BFRuntime* runtime, BFNodeId position, BFNodeId child) {
    runtime->pendingWrites.push_back(messages::Insert{toCpp(position), toCpp(child)});
}

void bf_remove(BFRuntime* runtime, BFNodeId node) {
    runtime->pendingWrites.push_back(messages::Remove{toCpp(node)});
}

BFCreatedIds bf_publish_writes(BFRuntime* runtime) {
    runtime->createdIds.clear();
    runtime->nextLocalId = 0;

    transport::append(runtime->connections, runtime->connection, messages::frame(runtime->nextFrameId++, messages::EOS{}));
    for (const auto& write : runtime->pendingWrites) {
        transport::append(runtime->connections, runtime->connection, messages::frame(runtime->nextFrameId++, write));
    }
    transport::append(runtime->connections, runtime->connection, messages::frame(runtime->nextFrameId++, messages::EOS{}));

    size_t acked = 0;
    while (acked < runtime->pendingWrites.size()) {
        transport::wait(runtime->connections, runtime->connection);

        for (const auto& frame : transport::drain(runtime->connections, runtime->connection)) {
            const auto [id, message] = messages::unframe(frame);
            const auto& ack = std::get<messages::Ack>(*message);

            if (const auto* created = std::get_if<messages::Created>(&ack)) {
                runtime->createdIds.push_back(created->node.id);
            }
            ++acked;
        }
    }

    runtime->pendingWrites.clear();
    return {runtime->createdIds.data(), runtime->createdIds.size()};
}

BFValue bf_read(BFRuntime* runtime, BFNodeId node, BFPropertyId property) {
    runtime->readValue.clear();
    runtime->readOperands.clear();

    const messages::Read read{toCpp(node), static_cast<Property>(property)};
    transport::append(runtime->connections, runtime->connection, messages::frame(runtime->nextFrameId++, read));

    std::deque<transport::Frame> frames;
    while (frames.empty()) {
        transport::wait(runtime->connections, runtime->connection);
        frames = transport::drain(runtime->connections, runtime->connection);
    }

    const auto [id, message] = messages::unframe(frames.front());
    const auto& ack = std::get<messages::Ack>(*message);

    if (const auto* value = std::get_if<messages::Value>(&ack)) {
        runtime->readValue = value->operands;
        for (const auto& operand : runtime->readValue) {
            runtime->readOperands.push_back(toC(operand));
        }
    }

    return {runtime->readOperands.data(), runtime->readOperands.size()};
}
