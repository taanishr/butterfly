#pragma once

#include "messages.hpp"
#include "serialization.hpp"
#include "transport/transport.hpp"
#include <cstdint>
#include <expected>
#include <utility>

namespace messages {
    transport::Frame frame(uint32_t id, const Message& message);
    std::pair<uint32_t, std::expected<Message, serialization::DeserializationFailure>> unframe(const transport::Frame& frame);
}
