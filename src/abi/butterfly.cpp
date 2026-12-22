#include "butterfly.h"
#include "common/overloaded.hpp"
#include "gui/startup.hpp"
#include "protocol/framing.hpp"
#include <crt_externs.h>
#include <dlfcn.h>
#include <filesystem>
#include <spawn.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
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

    BFModifiers toC(const gui::Modifiers& modifiers) {
        return {modifiers.shift, modifiers.ctrl, modifiers.alt, modifiers.meta};
    }

    BFEvent toC(const messages::Event& event) {
        BFEvent converted{
            .type = static_cast<BFEventType>(event.type),
            .candidates = reinterpret_cast<const uint64_t*>(event.candidates.data()),
            .candidateCount = event.candidates.size()
        };

        std::visit(Overloaded{
            [&](const gui::MousePayload& mouse) {
                converted.mouse = {
                    mouse.position.x,
                    mouse.position.y,
                    static_cast<BFMouseButton>(mouse.button),
                    toC(mouse.modifiers)
                };
            },
            [&](const gui::KeyboardPayload& keyboard) {
                converted.keyboard = {keyboard.keyCode, toC(keyboard.modifiers)};
            },
            [&](const gui::ScrollPayload& scroll) {
                converted.scroll = {
                    scroll.position.x,
                    scroll.position.y,
                    scroll.dx,
                    scroll.dy,
                    toC(scroll.modifiers)
                };
            },
            [](const gui::FocusPayload&) {}
        }, event.payload);

        return converted;
    }
}

struct BFRuntime {
    transport::ConnectionManager& connections;
    transport::ConnectionID connection;
    transport::ConnectionID eventConnection;
    std::vector<messages::Write> pendingWrites;
    std::vector<uint64_t> createdIds;
    std::vector<messages::Operand> readValue;
    std::vector<BFOperand> readOperands;
    std::vector<messages::Event> receivedEvents;
    std::vector<BFEvent> events;
    uint64_t nextLocalId{0};
    uint32_t nextFrameId{0};
};

void bf_run_shared(void (*entry)(BFRuntime* runtime, void* args), void* args) {
    transport::ConnectionManager connections;
    const auto [guiConnection, runtimeConnection] = *connections.setup_shared();
    const auto [guiEvents, runtimeEvents] = *connections.setup_shared();
    BFRuntime runtime{connections, runtimeConnection, runtimeEvents};

    std::thread{entry, &runtime, args}.detach();
    runGui(connections, guiConnection, guiEvents);
}

BFRuntime* bf_launch_gui(void) {
    int fds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
        return nullptr;
    }
    const auto [runtimeFd, guiFd] = fds;

    int eventFds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, eventFds) != 0) {
        close(runtimeFd);
        close(guiFd);
        return nullptr;
    }
    const auto [runtimeEventFd, guiEventFd] = eventFds;

    Dl_info library;
    dladdr(reinterpret_cast<const void*>(&bf_launch_gui), &library);
    std::string path = std::filesystem::path{library.dli_fname}.parent_path() / "butterfly-gui";
    std::string fdArg = std::to_string(guiFd);
    std::string eventFdArg = std::to_string(guiEventFd);
    char* argv[] = {path.data(), fdArg.data(), eventFdArg.data(), nullptr};

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addclose(&actions, runtimeFd);
    posix_spawn_file_actions_addclose(&actions, runtimeEventFd);

    pid_t pid;
    const int result = posix_spawn(&pid, path.c_str(), &actions, nullptr, argv, *_NSGetEnviron());
    posix_spawn_file_actions_destroy(&actions);
    close(guiFd);
    close(guiEventFd);

    if (result != 0) {
        close(runtimeFd);
        close(runtimeEventFd);
        return nullptr;
    }

    auto* connections = new transport::ConnectionManager;
    return new BFRuntime{*connections, *connections->setup_ipc(runtimeFd), *connections->setup_ipc(runtimeEventFd)};
}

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

void bf_listen(BFRuntime* runtime, BFNodeId node, BFEventType type) {
    runtime->pendingWrites.push_back(messages::Listen{toCpp(node), static_cast<gui::EventType>(type)});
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

        const auto drained = transport::drain(runtime->connections, runtime->connection);
        if (!drained) {
            _exit(0);
        }
        const auto& frames = *drained;

        for (const auto& frame : frames) {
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

BFValue bf_read(BFRuntime* runtime, uint64_t nodeId, BFPropertyId property) {
    runtime->readValue.clear();
    runtime->readOperands.clear();

    const messages::Read read{messages::Known{nodeId}, static_cast<Property>(property)};
    transport::append(runtime->connections, runtime->connection, messages::frame(runtime->nextFrameId++, read));

    std::deque<transport::Frame> frames;
    while (frames.empty()) {
        transport::wait(runtime->connections, runtime->connection);
        const auto drained = transport::drain(runtime->connections, runtime->connection);
        if (!drained) {
            _exit(0);
        }
        frames = *drained;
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

BFEvents bf_wait_events(BFRuntime* runtime) {
    runtime->receivedEvents.clear();
    runtime->events.clear();

    while (runtime->receivedEvents.empty()) {
        transport::wait(runtime->connections, runtime->eventConnection);
        const auto drained = transport::drain(runtime->connections, runtime->eventConnection);
        if (!drained) {
            _exit(0);
        }

        for (const auto& frame : *drained) {
            const auto [id, message] = messages::unframe(frame);
            runtime->receivedEvents.push_back(std::get<messages::Event>(*message));
        }
    }

    for (const auto& event : runtime->receivedEvents) {
        runtime->events.push_back(toC(event));
    }

    return {runtime->events.data(), runtime->events.size()};
}
