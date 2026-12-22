#pragma once

#include "channels.hpp"
#include "transport/transport.hpp"

void messageThread(
    transport::ConnectionManager& connections,
    transport::ConnectionID connection,
    tree::WriteChannel& writeChannel,
    tree::SnapshotChannel& snapshotChannel
);
