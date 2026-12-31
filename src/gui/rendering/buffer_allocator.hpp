//
//  buffer_allocator.hpp
//  gui
//
//  Created by Taanish Reja on 11/23/25.
//

#pragma once
#include "gui/platform/macos/metal_buffer_ops.hpp"
#include "gui/platform/macos/metal_imports.hpp"
#include <cstdint>
#include <deque>
#include <print>
#include <span>

using BufferHandle = uint64_t;

using DrawableTLSF = Allocator::TLSFAllocator<MTL::Buffer, 32, 16, 256>;
using DrawableAllocation = Allocator::Allocation<MTL::Buffer, DrawableTLSF>;

struct DeferredFree {
    uint64_t frame;
    DrawableAllocation allocation;
};

struct DrawableBufferAllocator;

struct BufferBinding {
    MTL::Buffer* buffer;
    size_t offset;
};

struct DrawableBuffer {
    DrawableBufferAllocator* allocator;
    BufferHandle bufferId;
    DrawableAllocation allocation;

    BufferHandle handle();
    BufferBinding binding() const;
    size_t capacity() const;
    std::span<std::byte> data() const;

    DrawableBuffer(DrawableBufferAllocator& allocator, BufferHandle bufferId, DrawableAllocation allocation);
    DrawableBuffer(DrawableBuffer&&) noexcept;
    DrawableBuffer& operator=(DrawableBuffer&& other);
    
    DrawableBuffer(const DrawableBuffer&) = delete;
    DrawableBuffer& operator=(DrawableBuffer& other) = delete;

    ~DrawableBuffer();
};

struct DrawableBufferAllocator{
    BufferHandle nextId = 0;
    MTL::Device* device;

    DrawableBufferAllocator(MTL::Device* device);

    DrawableBuffer allocate(size_t size);
    void resize(DrawableBuffer& buffer, size_t newSize);

    void retire(DrawableAllocation allocation);
    void reclaim(uint64_t completedFrame);
    void markSubmitted(uint64_t frame);

private:
    static constexpr size_t CHUNK_SIZE = size_t{1} << 20;

    DrawableTLSF tlsf;
    std::deque<DeferredFree> deferredFrees;
    uint64_t lastSubmittedFrame = 0;
};

