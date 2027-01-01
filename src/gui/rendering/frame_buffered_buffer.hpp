#pragma once

#include "buffer_allocator.hpp"
#include "gui/debug/instrumentation.hpp"
#include <cstdint>
#include <optional>
#include <vector>

template <typename T>
struct FrameBufferedBuffer {
    FrameBufferedBuffer<T>(DrawableBufferAllocator& allocator, size_t size, uint64_t numFrames):
        allocator{allocator},
        numFrames{numFrames}
    {
        for (int i = 0; i < numFrames; ++i) {
            buffers.push_back(DrawableBuffer{allocator.allocate(size)});
        }
    }

    void write(uint64_t frameIndex, const T* data, size_t length, size_t offset = 0) {
        instrumentation::recordBufferWrite(length);
        if (lastWriteFrame != frameIndex) {
            current = (current + 1) % numFrames;
            lastWriteFrame = frameIndex;
        }
        auto& buffer = buffers[current];

        if (offset + length > buffer.capacity()) {
            allocator.resize(buffer, offset + length);
        }

        std::memcpy(buffer.data().data() + offset, data, length);
    }

    BufferHandle getBufferHandle() {
        return buffers[current].handle();
    }

    BufferBinding getBinding() const {
        return buffers[current].binding();
    }

    std::span<std::byte> data() const {
        return buffers[current].data();
    }

    std::vector<DrawableBuffer> buffers;
    DrawableBufferAllocator& allocator;
    uint64_t numFrames;
    uint64_t current{0};
    std::optional<uint64_t> lastWriteFrame;
};
