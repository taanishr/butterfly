#pragma once

#include "transport/transport.hpp"

void runGui(transport::ConnectionManager& connections, transport::ConnectionID connection, transport::ConnectionID eventConnection);

extern "C" void bf_gui_main(int fd, int eventFd);
