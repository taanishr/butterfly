#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define MTK_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION

#include "gui/platform/macos/window.hpp"
#include "startup.hpp"

void runGui(transport::ConnectionManager& connections, transport::ConnectionID connection) {
    sleep(1);

    NS::AutoreleasePool* autoreleasePool = NS::AutoreleasePool::alloc()->init();

    AppDelegate appDelegate{connections, connection};

    NS::Application* app = NS::Application::sharedApplication();
    app->setDelegate(&appDelegate);
    app->run();

    autoreleasePool->release();
}

void bf_gui_main(int fd) {
    transport::ConnectionManager connections;
    const auto connection = *connections.setup_ipc(fd);
    runGui(connections, connection);
}
