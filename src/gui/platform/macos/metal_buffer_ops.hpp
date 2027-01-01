#pragma once

#include "common/allocator.hpp"
#include "gui/platform/macos/metal_imports.hpp"

namespace Allocator {
    template <>
    struct BufferOps<MTL::Buffer> {
        using owner_type = NS::SharedPtr<MTL::Buffer>;

        MTL::Device* device = nullptr;

        auto max_size() const -> size_type {
            return device ? device->maxBufferLength() : 0;
        }

        auto create(size_type size) const -> owner_type {
            if (size == 0 || size > max_size()) {
                return {};
            }
            return NS::TransferPtr(device->newBuffer(size, MTL::ResourceStorageModeShared));
        }

        static auto contents(MTL::Buffer* buffer) -> std::span<std::byte> {
            return {static_cast<std::byte*>(buffer->contents()), buffer->length()};
        }
    };
}
