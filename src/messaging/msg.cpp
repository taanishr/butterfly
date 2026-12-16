#include "msg.h"
#include "overloaded.hpp"
#include <cstring>
#include <mutex>
#include <sys/socket.h>

namespace messages {
    void Log::append(Message&& message) {
        std::lock_guard lock{mutex};
        messages.push_back(std::move(message));
        ready.notify_one();
    }

    void Log::wait() {
        std::unique_lock lock{mutex};
        while (messages.empty()) {
            ready.wait(lock);
        }
    }

    std::deque<Message> Log::drain() {
        std::lock_guard lock{mutex};
        std::deque<Message> drained;
        drained.swap(messages);
        return drained;
    }

    std::expected<ConnectionID, ConnectionFailure> ConnectionManager::setup_shared() {
        if (conns.contains(next_conn)) {
            return std::unexpected{ConnectionFailure::ManagerFull};
        }

        const ConnectionID id = next_conn;
        conns.emplace(id, std::make_unique<Log>());
        ++next_conn;
        return id;
    }
    
    std::expected<ConnectionID, ConnectionFailure> ConnectionManager::setup_ipc(int fd) {
        if (conns.contains(next_conn)) {
            return std::unexpected{ConnectionFailure::ManagerFull};
        }

        const ConnectionID id = next_conn;
        conns.emplace(id, Socket{.fd = fd});
        ++next_conn;
        return id;
    }

    void append(ConnectionManager& cm, ConnectionID connId, Message&& message) {
        std::visit(Overloaded{
            [&](std::unique_ptr<Log>& log) {
                log->append(std::move(message));
            },
            [&](Socket& socket) {
                socket.outgoing.insert(socket.outgoing.end(), message.payload.begin(), message.payload.end());

                size_t sent = 0;
                while (sent < socket.outgoing.size()) {
                    const ssize_t result = send(socket.fd, socket.outgoing.data() + sent, socket.outgoing.size() - sent, MSG_DONTWAIT);
                    if (result <= 0) {
                        break;
                    }
                    sent += static_cast<size_t>(result);
                }

                socket.outgoing.erase(socket.outgoing.begin(), socket.outgoing.begin() + sent);
            },
        }, cm.conns.at(connId));
    }

    std::deque<Message> drain(ConnectionManager& cm, ConnectionID connId) {
        return std::visit(Overloaded{
            [](std::unique_ptr<Log>& log) {
                return log->drain();
            },
            [](Socket& socket) {
                std::array<std::byte, 4096> buffer;
                while (true) {
                    const ssize_t result = recv(socket.fd, buffer.data(), buffer.size(), MSG_DONTWAIT);
                    if (result <= 0) {
                        break;
                    }
                    socket.pending.insert(socket.pending.end(), buffer.begin(), buffer.begin() + result);
                }

                std::deque<Message> drained;
                size_t offset = 0;
                while (socket.pending.size() - offset >= sizeof(Header)) {
                    Header header;
                    std::memcpy(&header, socket.pending.data() + offset, sizeof(Header));

                    if (header.length < sizeof(Header)) {
                        break;
                    }

                    if (socket.pending.size() - offset < header.length) {
                        break;
                    }

                    const auto start = socket.pending.begin() + offset;
                    drained.push_back(Message{.payload = {start, start + header.length}});
                    offset += header.length;
                }

                socket.pending.erase(socket.pending.begin(), socket.pending.begin() + offset);
                return drained;
            },
        }, cm.conns.at(connId));
    }
}