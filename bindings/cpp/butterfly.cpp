#include "butterfly.hpp"

namespace butterfly {
    void run(void (*draw)()) {
        bf_run_shared([](BFRuntime* connection, void* args) {
            gui::Runtime runtime{connection};
            gui::currentRuntime = &runtime;

            reinterpret_cast<void (*)()>(args)();
            runtime.publish();

            while (true) {
                const auto received = bf_wait_events(connection);
                for (size_t i = 0; i < received.count; ++i) {
                    runtime.dispatch(received.events[i]);
                }
                runtime.publish();
            }
        },reinterpret_cast<void*>(draw));
    }
}
