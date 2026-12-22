#pragma once

#include "render_tree.hpp"
#include "transport/transport.hpp"

void messageThread(
    transport::ConnectionManager& connections,
    transport::ConnectionID connection,
    tree::WriteChannel& writeChannel,
    tree::SnapshotChannel& snapshotChannel
);
