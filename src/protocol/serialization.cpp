#include "serialization.hpp"
#include "common/overloaded.hpp"
#include <cstdint>
#include <cstring>
#include <string>
#include <variant>

namespace serialization {
    namespace {
        template <typename T>
        void write(std::vector<std::byte>& bytes, T value) {
            const auto* start = reinterpret_cast<const std::byte*>(&value);
            bytes.insert(bytes.end(), start, start + sizeof(T));
        }

        void write(std::vector<std::byte>& bytes, const std::string& value) {
            write(bytes, static_cast<uint32_t>(value.size()));
            const auto* start = reinterpret_cast<const std::byte*>(value.data());
            bytes.insert(bytes.end(), start, start + value.size());
        }
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Operand& operand) {
        std::visit(Overloaded{
            [&](int64_t value) {
                write(bytes, OperandTag::Integer);
                write(bytes, value);
            },
            [&](double value) {
                write(bytes, OperandTag::Float);
                write(bytes, value);
            },
            [&](const style::Size& value) {
                write(bytes, OperandTag::Size);
                write(bytes, value.value);
                write(bytes, static_cast<uint8_t>(value.unit));
            },
            [&](const std::string& value) {
                write(bytes, OperandTag::String);
                write(bytes, value);
            },
        }, operand);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::NodeID& node) {
        std::visit(Overloaded{
            [&](const messages::Known& known) {
                write(bytes, IdTag::Known);
                write(bytes, known.id);
            },
            [&](const messages::Unknown& unknown) {
                write(bytes, IdTag::Unknown);
                write(bytes, unknown.id);
            },
        }, node);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Write& operation) {
        std::visit(Overloaded{
            [&](const messages::Create& op) {
                write(bytes, WriteTag::Create);
                write(bytes, op.kind);
                write(bytes, op.local.id);
            },
            [&](const messages::SetProperty& op) {
                write(bytes, WriteTag::SetProperty);
                serialize(bytes, op.node);
                write(bytes, op.property);
                write(bytes, static_cast<uint32_t>(op.operands.size()));
                for (const auto& operand : op.operands) {
                    serialize(bytes, operand);
                }
            },
            [&](const messages::Unset& op) {
                write(bytes, WriteTag::Unset);
                serialize(bytes, op.node);
                write(bytes, op.property);
            },
            [&](const messages::Append& op) {
                write(bytes, WriteTag::Append);
                serialize(bytes, op.parent);
                serialize(bytes, op.child);
            },
            [&](const messages::Insert& op) {
                write(bytes, WriteTag::Insert);
                serialize(bytes, op.position);
                serialize(bytes, op.child);
            },
            [&](const messages::Remove& op) {
                write(bytes, WriteTag::Remove);
                serialize(bytes, op.node);
            },
            [&](const messages::Listen& op) {
                write(bytes, WriteTag::Listen);
                serialize(bytes, op.node);
                write(bytes, op.type);
            },
        }, operation);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Read& op) {
        serialize(bytes, op.node);
        write(bytes, op.property);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Ack& ack) {
        std::visit(Overloaded{
            [&](const messages::Created& created) {
                write(bytes, AckTag::Created);
                write(bytes, created.node.id);
            },
            [&](const messages::Value& value) {
                write(bytes, AckTag::Value);
                write(bytes, static_cast<uint32_t>(value.operands.size()));
                for (const auto& operand : value.operands) {
                    serialize(bytes, operand);
                }
            },
            [&](const messages::Applied&) {
                write(bytes, AckTag::Applied);
            },
            [&](const messages::Failed& failed) {
                write(bytes, AckTag::Failed);
                write(bytes, failed.reason);
            },
        }, ack);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Event& event) {
        write(bytes, event.type);
        write(bytes, static_cast<uint32_t>(event.candidates.size()));
        for (const auto& candidate : event.candidates) {
            write(bytes, candidate.id);
        }
        std::visit([&](const auto& payload) {
            write(bytes, payload);
        }, event.payload);
    }

    void serialize(std::vector<std::byte>& bytes, const messages::Message& message) {
        std::visit(Overloaded{
            [&](const messages::Write& op) {
                write(bytes, MessageTag::Write);
                serialize(bytes, op);
            },
            [&](const messages::Read& op) {
                write(bytes, MessageTag::Read);
                serialize(bytes, op);
            },
            [&](const messages::EOS&) {
                write(bytes, MessageTag::EOS);
            },
            [&](const messages::Ack& ack) {
                write(bytes, MessageTag::Ack);
                serialize(bytes, ack);
            },
            [&](const messages::Event& event) {
                write(bytes, MessageTag::Event);
                serialize(bytes, event);
            },
        }, message);
    }

    namespace {
        template <typename T>
        std::expected<T, DeserializationFailure> read(std::span<const std::byte>& bytes) {
            if (bytes.size() < sizeof(T)) {
                return std::unexpected{DeserializationFailure::Truncated};
            }

            T value;
            std::memcpy(&value, bytes.data(), sizeof(T));
            bytes = bytes.subspan(sizeof(T));
            return value;
        }

        template <>
        std::expected<std::string, DeserializationFailure> read<std::string>(std::span<const std::byte>& bytes) {
            const auto length = read<uint32_t>(bytes);
            if (!length) {
                return std::unexpected{length.error()};
            }
            if (bytes.size() < *length) {
                return std::unexpected{DeserializationFailure::Truncated};
            }

            std::string value(reinterpret_cast<const char*>(bytes.data()), *length);
            bytes = bytes.subspan(*length);
            return value;
        }
    }

    std::expected<messages::Operand, DeserializationFailure> deserializeOperand(std::span<const std::byte>& bytes) {
        const auto tag = read<OperandTag>(bytes);
        if (!tag) {
            return std::unexpected{tag.error()};
        }

        switch (*tag) {
            case OperandTag::Integer: {
                return read<int64_t>(bytes);
            }
            case OperandTag::Float: {
                return read<double>(bytes);
            }
            case OperandTag::Size: {
                const auto value = read<float>(bytes);
                if (!value) {
                    return std::unexpected{value.error()};
                }

                const auto unit = read<uint8_t>(bytes);
                if (!unit) {
                    return std::unexpected{unit.error()};
                }
                if (*unit > static_cast<uint8_t>(style::Unit::FitContent)) {
                    return std::unexpected{DeserializationFailure::InvalidValue};
                }

                style::Size size;
                size.value = *value;
                size.unit = static_cast<style::Unit>(*unit);
                return size;
            }
            case OperandTag::String: {
                return read<std::string>(bytes);
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }

    std::expected<messages::NodeID, DeserializationFailure> deserializeNodeID(std::span<const std::byte>& bytes) {
        const auto tag = read<IdTag>(bytes);
        if (!tag) {
            return std::unexpected{tag.error()};
        }

        const auto id = read<uint64_t>(bytes);
        if (!id) {
            return std::unexpected{id.error()};
        }

        switch (*tag) {
            case IdTag::Known: {
                return messages::Known{*id};
            }
            case IdTag::Unknown: {
                return messages::Unknown{*id};
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }

    std::expected<messages::Write, DeserializationFailure> deserializeWrite(std::span<const std::byte>& bytes) {
        const auto tag = read<WriteTag>(bytes);
        if (!tag) {
            return std::unexpected{tag.error()};
        }

        switch (*tag) {
            case WriteTag::Create: {
                const auto kind = read<ElementKind>(bytes);
                if (!kind) {
                    return std::unexpected{kind.error()};
                }
                if (*kind > ElementKind::Svg) {
                    return std::unexpected{DeserializationFailure::InvalidValue};
                }

                const auto local = read<uint64_t>(bytes);
                if (!local) {
                    return std::unexpected{local.error()};
                }

                return messages::Create{*kind, messages::Unknown{*local}};
            }
            case WriteTag::SetProperty: {
                const auto node = deserializeNodeID(bytes);
                if (!node) {
                    return std::unexpected{node.error()};
                }

                const auto property = read<Property>(bytes);
                if (!property) {
                    return std::unexpected{property.error()};
                }

                const auto count = read<uint32_t>(bytes);
                if (!count) {
                    return std::unexpected{count.error()};
                }

                std::vector<messages::Operand> operands;
                for (uint32_t i = 0; i < *count; ++i) {
                    auto operand = deserializeOperand(bytes);
                    if (!operand) {
                        return std::unexpected{operand.error()};
                    }
                    operands.push_back(std::move(*operand));
                }

                return messages::SetProperty{*node, *property, std::move(operands)};
            }
            case WriteTag::Unset: {
                const auto node = deserializeNodeID(bytes);
                if (!node) {
                    return std::unexpected{node.error()};
                }

                const auto property = read<Property>(bytes);
                if (!property) {
                    return std::unexpected{property.error()};
                }

                return messages::Unset{*node, *property};
            }
            case WriteTag::Append: {
                const auto parent = deserializeNodeID(bytes);
                if (!parent) {
                    return std::unexpected{parent.error()};
                }

                const auto child = deserializeNodeID(bytes);
                if (!child) {
                    return std::unexpected{child.error()};
                }

                return messages::Append{*parent, *child};
            }
            case WriteTag::Insert: {
                const auto position = deserializeNodeID(bytes);
                if (!position) {
                    return std::unexpected{position.error()};
                }

                const auto child = deserializeNodeID(bytes);
                if (!child) {
                    return std::unexpected{child.error()};
                }

                return messages::Insert{*position, *child};
            }
            case WriteTag::Listen: {
                const auto node = deserializeNodeID(bytes);
                if (!node) {
                    return std::unexpected{node.error()};
                }

                const auto type = read<gui::EventType>(bytes);
                if (!type) {
                    return std::unexpected{type.error()};
                }
                if (*type > gui::EventType::ScrollWheel) {
                    return std::unexpected{DeserializationFailure::InvalidValue};
                }

                return messages::Listen{*node, *type};
            }
            case WriteTag::Remove: {
                const auto node = deserializeNodeID(bytes);
                if (!node) {
                    return std::unexpected{node.error()};
                }

                return messages::Remove{*node};
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }

    std::expected<messages::Read, DeserializationFailure> deserializeRead(std::span<const std::byte>& bytes) {
        const auto node = deserializeNodeID(bytes);
        if (!node) {
            return std::unexpected{node.error()};
        }

        const auto property = read<Property>(bytes);
        if (!property) {
            return std::unexpected{property.error()};
        }

        return messages::Read{*node, *property};
    }

    std::expected<messages::Ack, DeserializationFailure> deserializeAck(std::span<const std::byte>& bytes) {
        const auto tag = read<AckTag>(bytes);
        if (!tag) {
            return std::unexpected{tag.error()};
        }

        switch (*tag) {
            case AckTag::Created: {
                const auto id = read<uint64_t>(bytes);
                if (!id) {
                    return std::unexpected{id.error()};
                }

                return messages::Created{messages::Known{*id}};
            }
            case AckTag::Value: {
                const auto count = read<uint32_t>(bytes);
                if (!count) {
                    return std::unexpected{count.error()};
                }

                std::vector<messages::Operand> operands;
                for (uint32_t i = 0; i < *count; ++i) {
                    auto operand = deserializeOperand(bytes);
                    if (!operand) {
                        return std::unexpected{operand.error()};
                    }
                    operands.push_back(std::move(*operand));
                }

                return messages::Value{std::move(operands)};
            }
            case AckTag::Applied: {
                return messages::Applied{};
            }
            case AckTag::Failed: {
                const auto reason = read<Failure>(bytes);
                if (!reason) {
                    return std::unexpected{reason.error()};
                }

                return messages::Failed{*reason};
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }

    std::expected<gui::EventPayload, DeserializationFailure> deserializePayload(gui::EventType type, std::span<const std::byte>& bytes) {
        switch (type) {
            case gui::EventType::MouseDown:
            case gui::EventType::MouseUp:
            case gui::EventType::MouseMove:
            case gui::EventType::MouseDrag:
            case gui::EventType::MouseEnter:
            case gui::EventType::MouseLeave:
            case gui::EventType::Click: {
                return read<gui::MousePayload>(bytes);
            }
            case gui::EventType::KeyDown:
            case gui::EventType::KeyUp: {
                return read<gui::KeyboardPayload>(bytes);
            }
            case gui::EventType::Focus:
            case gui::EventType::Blur: {
                return read<gui::FocusPayload>(bytes);
            }
            case gui::EventType::ScrollWheel: {
                return read<gui::ScrollPayload>(bytes);
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }

    std::expected<messages::Event, DeserializationFailure> deserializeEvent(std::span<const std::byte>& bytes) {
        const auto type = read<gui::EventType>(bytes);
        if (!type) {
            return std::unexpected{type.error()};
        }

        const auto count = read<uint32_t>(bytes);
        if (!count) {
            return std::unexpected{count.error()};
        }

        std::vector<messages::Known> candidates;
        for (uint32_t i = 0; i < *count; ++i) {
            const auto id = read<uint64_t>(bytes);
            if (!id) {
                return std::unexpected{id.error()};
            }
            candidates.push_back({*id});
        }

        const auto payload = deserializePayload(*type, bytes);
        if (!payload) {
            return std::unexpected{payload.error()};
        }

        return messages::Event{*type, std::move(candidates), *payload};
    }

    std::expected<messages::Message, DeserializationFailure> deserialize(std::span<const std::byte>& bytes) {
        const auto tag = read<MessageTag>(bytes);
        if (!tag) {
            return std::unexpected{tag.error()};
        }

        switch (*tag) {
            case MessageTag::Write: {
                return deserializeWrite(bytes);
            }
            case MessageTag::Read: {
                return deserializeRead(bytes);
            }
            case MessageTag::EOS: {
                return messages::EOS{};
            }
            case MessageTag::Ack: {
                return deserializeAck(bytes);
            }
            case MessageTag::Event: {
                return deserializeEvent(bytes);
            }
        }

        return std::unexpected{DeserializationFailure::InvalidValue};
    }
}
