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
#include <variant>
#include <vector>


// how are messages going to work?

namespace messages {
    // enum class MessageDomain {
    //     Shared, // same process; diff threads
    //     Interprocess, // inter process communication
    // };


    // header for messages
    struct Header {
        uint32_t length;
        uint32_t id;
    };

    // message abstraction
    struct Message {
        std::vector<std::byte> payload;
    };

    struct Log {
        void append(Message&& message);
        std::deque<Message> drain();
        void wait();

        std::deque<Message> messages;
        std::mutex mutex;
        std::condition_variable ready;
    };

    struct Socket {
        int fd;
        std::vector<std::byte> pending;
        std::vector<std::byte> outgoing;
    };

    using ConnectionID = uint8_t;
    using Connection = std::variant<Socket, std::unique_ptr<Log>>;

    enum class ConnectionFailure {
        ManagerFull,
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
            set up a queue, return the conn_id
        */
        std::expected<ConnectionID, ConnectionFailure> setup_shared();
    };

    /*  
        looks up the connection and sends one message. On an fd it writes the length and bytes. On a queue it pushes the message under the lock.
    */
    void append(ConnectionManager& cm, ConnectionID connId, Message&& message);

    /*
        change ret type, but return all available messages you see
    */
    std::deque<Message> drain(ConnectionManager& cm, ConnectionID connId);
}