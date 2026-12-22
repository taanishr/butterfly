#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define MTK_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION

#include "gui/platform/macos/window.hpp"
#include "startup.hpp"

void runGui(transport::ConnectionManager& connections, transport::ConnectionID connection, transport::ConnectionID eventConnection) {
    NS::AutoreleasePool* autoreleasePool = NS::AutoreleasePool::alloc()->init();

    AppDelegate appDelegate{connections, connection, eventConnection};

    NS::Application* app = NS::Application::sharedApplication();
    app->setDelegate(&appDelegate);
    app->run();

    autoreleasePool->release();
}

void bf_gui_main(int fd, int eventFd) {
    transport::ConnectionManager connections;
    const auto connection = *connections.setup_ipc(fd);
    const auto eventConnection = *connections.setup_ipc(eventFd);
    runGui(connections, connection, eventConnection);
}
