#pragma once

#include "common/allocator.hpp"
#include "gui/rendering/metal_imports.hpp"

namespace Allocator {
    template <>
    struct BufferOps<MTL::Buffer> {
        using owner_type = NS::SharedPtr<MTL::Buffer>;

        MTL::Device* device = nullptr;

        auto create(size_type size) const -> owner_type {
            if (!device || size == 0 || size > device->maxBufferLength()) {
                return {};
            }
            return NS::TransferPtr(device->newBuffer(size, MTL::ResourceStorageModeShared));
        }

        static auto contents(MTL::Buffer* buffer) -> std::span<std::byte> {
            return {static_cast<std::byte*>(buffer->contents()), buffer->length()};
        }
    };
}
