#include "butterfly.hpp"

namespace butterfly {
    void run(void (*draw)()) {
        bf_run_shared([](BFRuntime* connection, void* args) {
            gui::Runtime runtime{connection};
            gui::currentRuntime = &runtime;

            reinterpret_cast<void (*)()>(args)();
            runtime.publish();
        }, reinterpret_cast<void*>(draw));
    }
}
