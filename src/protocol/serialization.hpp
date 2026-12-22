#pragma once

#include "messages.hpp"
#include <cstddef>
#include <expected>
#include <span>
#include <vector>

namespace serialization {
    enum class DeserializationFailure {
        Truncated,
        InvalidValue,
    };

    void serialize(std::vector<std::byte>& bytes, const messages::Message& message);
    std::expected<messages::Message, DeserializationFailure> deserialize(std::span<const std::byte>& bytes);
}
