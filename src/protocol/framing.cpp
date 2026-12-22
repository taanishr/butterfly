#include "framing.hpp"
#include <cstring>
#include <span>
#include <vector>

namespace messages {
    transport::Frame frame(uint32_t id, const Message& message) {
        std::vector<std::byte> bytes(sizeof(transport::Header));
        serialization::serialize(bytes, message);

        const transport::Header header{
            .length = static_cast<uint32_t>(bytes.size()),
            .id = id
        };
        std::memcpy(bytes.data(), &header, sizeof(header));

        return transport::Frame{.payload = std::move(bytes)};
    }

    std::pair<uint32_t, std::expected<Message, serialization::DeserializationFailure>> unframe(const transport::Frame& frame) {
        transport::Header header;
        std::memcpy(&header, frame.payload.data(), sizeof(header));

        std::span<const std::byte> bytes{frame.payload};
        bytes = bytes.subspan(sizeof(header));
        return {header.id, serialization::deserialize(bytes)};
    }
}
