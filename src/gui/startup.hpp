#pragma once

#include "transport/transport.hpp"

void runGui(transport::ConnectionManager& connections, transport::ConnectionID connection);

extern "C" void bf_gui_main(int fd);
