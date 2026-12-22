#pragma once

#include "gui/layout/layout.hpp"
#include "gui/tree/animation.hpp"
#include "protocol/messages.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace tree {
    using WriteResult = std::variant<std::monostate, uint64_t, Failure>;

    struct WriteChannel {
        std::vector<messages::Write> writes;
        std::vector<WriteResult> results;
        std::atomic<bool> ready{false};
    };

    struct ReleaseWrites {
        void operator()(WriteChannel* channel) const {
            channel->ready.store(false);
            channel->ready.notify_one();
        }
    };

    using AppliedWrites = std::unique_ptr<WriteChannel, ReleaseWrites>;

    struct NodeSnapshot {
        style::SharedDescriptor shared;
        layout::LayoutBox box{};
        simd_float3x3 transform;
        simd_float2 scrollOffset;
        std::optional<int64_t> zIndex;
        std::optional<std::string> text;
        std::optional<std::string> source;
        std::array<std::optional<animation::AnimationState>, animation::Animatable::Count> animations;
    };

    struct Snapshot {
        std::unordered_map<uint64_t, NodeSnapshot> nodes;
    };

    struct SnapshotChannel {
        void store(std::shared_ptr<const Snapshot> next) {
            std::lock_guard lock{mutex};
            current.swap(next);
        }

        std::shared_ptr<const Snapshot> load() {
            std::lock_guard lock{mutex};
            return current;
        }

        std::mutex mutex;
        std::shared_ptr<const Snapshot> current{std::make_shared<const Snapshot>()};
    };
}
