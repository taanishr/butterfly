//
//  buffer_allocator.cpp
//  gui
//
//  Created by Taanish Reja on 11/23/25.
//

#include "buffer_allocator.hpp"
#include <algorithm>
#include <utility>

DrawableBuffer::DrawableBuffer(DrawableBufferAllocator& allocator, BufferHandle bufferId, DrawableAllocation allocation):
    allocator{&allocator},
    bufferId{bufferId},
    allocation{std::move(allocation)}
{}

BufferHandle DrawableBuffer::handle() {
    return bufferId;
}

MTL::Buffer* DrawableBuffer::get() {
    return allocation.get();
}

size_t DrawableBuffer::offset() const {
    return allocation.offset();
}

size_t DrawableBuffer::capacity() const {
    return allocation.capacity();
}

std::span<std::byte> DrawableBuffer::data() const {
    return allocation.data();
}

DrawableBuffer::DrawableBuffer(DrawableBuffer&& other) noexcept:
    allocator{other.allocator},
    bufferId{std::exchange(other.bufferId, -1)},
    allocation{std::move(other.allocation)}
{}

DrawableBuffer& DrawableBuffer::operator=(DrawableBuffer&& other) {
    if (this != &other) {
        if (allocation.get()) {
            allocator->retire(std::move(allocation));
        }
        allocator = other.allocator;
        bufferId = std::exchange(other.bufferId, -1);
        allocation = std::move(other.allocation);
    }

    return *this;
}

DrawableBuffer::~DrawableBuffer() {
    if (allocation.get()) {
        allocator->retire(std::move(allocation));
    }
}

DrawableBufferAllocator::DrawableBufferAllocator(MTL::Device* device):
    device{device},
    tlsf{Allocator::BufferOps<MTL::Buffer>{device}, {.chunk_size = CHUNK_SIZE}}
{}

DrawableBuffer DrawableBufferAllocator::allocate(size_t size) {
    DrawableBuffer newBuffer {*this, nextId, tlsf.malloc(size).value()};
    nextId++;
    return newBuffer;
}

void DrawableBufferAllocator::resize(DrawableBuffer& db, size_t newSize) {
    size_t oldSize = db.capacity();

    if (newSize <= oldSize)
        return;

    auto newAllocation = tlsf.malloc(std::max(oldSize*2, newSize)).value();
    std::ranges::copy(db.data(), newAllocation.data().begin());

    retire(std::move(db.allocation));
    db.allocation = std::move(newAllocation);
}

void DrawableBufferAllocator::retire(DrawableAllocation allocation) {
    deferredFrees.push_back({lastSubmittedFrame, std::move(allocation)});
}

void DrawableBufferAllocator::reclaim(uint64_t completedFrame) {
    while (!deferredFrees.empty() && deferredFrees.front().frame <= completedFrame) {
        tlsf.free(std::move(deferredFrees.front().allocation));
        deferredFrees.pop_front();
    }
}

void DrawableBufferAllocator::markSubmitted(uint64_t frame) {
    lastSubmittedFrame = frame;
}
