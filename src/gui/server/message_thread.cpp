#include "message_thread.hpp"
#include "common/overloaded.hpp"
#include "properties.hpp"
#include "protocol/framing.hpp"

void messageThread(
    transport::ConnectionManager& connections,
    transport::ConnectionID connection,
    tree::WriteChannel& writeChannel,
    tree::SnapshotChannel& snapshotChannel
) {
    std::deque<transport::Frame> frames;
    bool reading = true;

    while (true) {
        if (frames.empty()) {
            transport::wait(connections, connection);
        }
        const auto snapshot = snapshotChannel.load();

        while (reading) {
            while (frames.empty()) {
                transport::wait(connections, connection);
                const auto drained = transport::drain(connections, connection);
                if (!drained) {
                    _exit(0);
                }
                frames.append_range(*drained);
            }

            const auto [id, message] = messages::unframe(frames.front());
            frames.pop_front();

            if (std::holds_alternative<messages::EOS>(*message)) {
                reading = false;
            } else {
                const auto& read = std::get<messages::Read>(*message);
                const auto node = snapshot->nodes.find(std::get<messages::Known>(read.node).id);

                messages::Ack ack = messages::Failed{Failure::UnknownNode};
                if (node != snapshot->nodes.end()) {
                    ack = messages::Value{tree::readProperty(node->second, read.property)};
                }
                transport::append(connections, connection, messages::frame(id, ack));
            }
        }

        std::vector<uint32_t> writeIds;

        while (true) {
            while (frames.empty()) {
                transport::wait(connections, connection);
                const auto drained = transport::drain(connections, connection);
                if (!drained) {
                    _exit(0);
                }
                frames.append_range(*drained);
            }

            const auto [id, message] = messages::unframe(frames.front());
            frames.pop_front();

            if (std::holds_alternative<messages::EOS>(*message)) {
                break;
            }

            writeChannel.writes.push_back(std::get<messages::Write>(*message));
            writeIds.push_back(id);
        }

        writeChannel.ready.store(true);
        writeChannel.ready.notify_one();
        writeChannel.ready.wait(true);

        for (size_t i = 0; i < writeIds.size(); ++i) {
            const auto ack = std::visit(Overloaded{
                [](std::monostate) -> messages::Ack {
                    return messages::Applied{};
                },
                [](uint64_t node) -> messages::Ack {
                    return messages::Created{messages::Known{node}};
                },
                [](Failure reason) -> messages::Ack {
                    return messages::Failed{reason};
                }
            }, writeChannel.results[i]);

            transport::append(connections, connection, messages::frame(writeIds[i], ack));
        }

        reading = true;
    }
}
