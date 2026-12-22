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
            nodes.emplace(ids.ids[i], created[i]);
        }
        created.clear();
    }

    void Runtime::dispatch(const BFEvent& received) {
        Event event{static_cast<EventType>(received.type)};

        switch (event.type) {
            case EventType::MouseDown:
            case EventType::MouseUp:
            case EventType::MouseMove:
            case EventType::MouseDrag:
            case EventType::MouseEnter:
            case EventType::MouseLeave:
            case EventType::Click: {
                const auto& mouse = received.mouse;
                event.payload = MousePayload{{mouse.x, mouse.y}, static_cast<MouseButton>(mouse.button), mouse.modifiers};
                break;
            }
            case EventType::KeyDown:
            case EventType::KeyUp: {
                event.payload = KeyboardPayload{received.keyboard.keyCode, received.keyboard.modifiers};
                break;
            }
            case EventType::ScrollWheel: {
                const auto& scroll = received.scroll;
                event.payload = ScrollPayload{{scroll.x, scroll.y}, scroll.dx, scroll.dy, scroll.modifiers};
                break;
            }
            case EventType::Focus:
            case EventType::Blur: {
                event.payload = FocusPayload{};
                break;
            }
        }

        for (size_t i = 0; i < received.candidateCount; ++i) {
            const auto found = nodes.find(received.candidates[i]);
            if (found == nodes.end()) {
                continue;
            }

            const auto node = found->second;
            const auto handlers = node->handlers.find(event.type);
            if (handlers == node->handlers.end()) {
                continue;
            }

            for (auto& handler : handlers->second) {
                handler(node, event);
                if (event.propagationStopped) {
                    return;
                }
            }
        }
    }
}
