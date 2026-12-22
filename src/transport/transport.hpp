#pragma once

/*
    IPC framework; used for managing state between runtimes
    passes 

*/

#include <cstddef>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <expected>
#include <memory>
#include <mutex>
#include <semaphore>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>


// how are frames going to work?

namespace transport {
    // enum class FrameDomain {
    //     Shared, // same process; diff threads
    //     Interprocess, // inter process communication
    // };


    // header for frames
    struct Header {
        uint32_t length;
        uint32_t id;
    };

    // frame abstraction
    struct Frame {
        std::vector<std::byte> payload;
    };

    struct Log {
        void append(Frame&& frame);
        std::deque<Frame> drain();
        void wait();

        std::deque<Frame> frames;
        std::mutex mutex;
        std::condition_variable ready;
    };

    struct Socket {
        int fd;
        std::vector<std::byte> pending;
        std::vector<std::byte> outgoing;
    };

    struct Shared {
        std::shared_ptr<Log> incoming;
        std::shared_ptr<Log> outgoing;
    };

    using ConnectionID = uint8_t;
    using Connection = std::variant<Socket, Shared>;

    enum class ConnectionFailure {
        ManagerFull,
        Closed,
    };

    // unified manager for threads/fds
    struct ConnectionManager {
        ConnectionID next_conn = 0;
        std::unordered_map<ConnectionID, Connection> conns;
        /*
            recieves a file descriptor and adds it to connections
        */
        std::expected<ConnectionID, ConnectionFailure> setup_ipc(int fd);

        /*
            set up a queue in each direction, return the conn_id of each end
        */
        std::expected<std::pair<ConnectionID, ConnectionID>, ConnectionFailure> setup_shared();
    };

    /*  
        looks up the connection and sends one frame. On an fd it writes the length and bytes. On a queue it pushes the frame under the lock.
    */
    void append(ConnectionManager& cm, ConnectionID connId, Frame&& frame);

    /*
        change ret type, but return all available frames you see
    */
    std::expected<std::deque<Frame>, ConnectionFailure> drain(ConnectionManager& cm, ConnectionID connId);

    void wait(ConnectionManager& cm, ConnectionID connId);
}