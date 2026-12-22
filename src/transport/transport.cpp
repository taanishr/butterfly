#include "transport.hpp"
#include "common/overloaded.hpp"
#include <cstring>
#include <mutex>
#include <poll.h>
#include <sys/socket.h>

namespace transport {
    void Log::append(Frame&& frame) {
        std::lock_guard lock{mutex};
        frames.push_back(std::move(frame));
        ready.notify_one();
    }

    void Log::wait() {
        std::unique_lock lock{mutex};
        while (frames.empty()) {
            ready.wait(lock);
        }
    }

    std::deque<Frame> Log::drain() {
        std::lock_guard lock{mutex};
        std::deque<Frame> drained;
        drained.swap(frames);
        return drained;
    }

    std::expected<std::pair<ConnectionID, ConnectionID>, ConnectionFailure> ConnectionManager::setup_shared() {
        const ConnectionID first = next_conn;
        const ConnectionID second = first + 1;
        if (conns.contains(first) || conns.contains(second)) {
            return std::unexpected{ConnectionFailure::ManagerFull};
        }

        auto a = std::make_shared<Log>();
        auto b = std::make_shared<Log>();
        conns.emplace(first, Shared{.incoming = b, .outgoing = a});
        conns.emplace(second, Shared{.incoming = a, .outgoing = b});
        next_conn += 2;
        return std::pair{first, second};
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

    void append(ConnectionManager& cm, ConnectionID connId, Frame&& frame) {
        std::visit(Overloaded{
            [&](Shared& shared) {
                shared.outgoing->append(std::move(frame));
            },
            [&](Socket& socket) {
                socket.outgoing.insert(socket.outgoing.end(), frame.payload.begin(), frame.payload.end());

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

    void wait(ConnectionManager& cm, ConnectionID connId) {
        std::visit(Overloaded{
            [](Shared& shared) {
                shared.incoming->wait();
            },
            [](Socket& socket) {
                pollfd readable{.fd = socket.fd, .events = POLLIN};
                poll(&readable, 1, -1);
            },
        }, cm.conns.at(connId));
    }

    std::expected<std::deque<Frame>, ConnectionFailure> drain(ConnectionManager& cm, ConnectionID connId) {
        return std::visit(Overloaded{
            [](Shared& shared) -> std::expected<std::deque<Frame>, ConnectionFailure> {
                return shared.incoming->drain();
            },
            [](Socket& socket) -> std::expected<std::deque<Frame>, ConnectionFailure> {
                std::array<std::byte, 4096> buffer;
                while (true) {
                    const ssize_t result = recv(socket.fd, buffer.data(), buffer.size(), MSG_DONTWAIT);
                    if (result == 0) {
                        return std::unexpected{ConnectionFailure::Closed};
                    }
                    if (result < 0) {
                        break;
                    }
                    socket.pending.insert(socket.pending.end(), buffer.begin(), buffer.begin() + result);
                }

                std::deque<Frame> drained;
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
                    drained.push_back(Frame{.payload = {start, start + header.length}});
                    offset += header.length;
                }

                socket.pending.erase(socket.pending.begin(), socket.pending.begin() + offset);
                return drained;
            },
        }, cm.conns.at(connId));
    }
}