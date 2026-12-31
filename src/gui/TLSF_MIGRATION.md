# TLSF migration plan

## 1. Expose allocation bindings

**`common/allocator.hpp`**

Extend `Allocation` to expose the underlying buffer, the allocation's byte offset, and its capacity. Keep the existing `data()` span for CPU access.

Keep `Block` private to the allocator.

## 2. Replace the underlying drawable allocator

**`rendering/buffer_allocator.hpp/.cpp`**

`DrawableBufferAllocator` will own a `TLSFAllocator` specialized for `MTL::Buffer`, the deferred free queue, and the last submitted frame number.

`DrawableBuffer` will own a TLSF allocation and hold a reference or pointer to its allocator.

Preserve its move-only semantics and RAII behavior. Destruction and move assignment must retire any existing allocation.

Implement resizing by allocating a larger region, copying the existing contents, retiring the previous allocation, and installing the replacement. Preserve the current geometric growth strategy.

## 3. Implement deferred deallocation

**`rendering/buffer_allocator.hpp/.cpp`**

Store each retired allocation alongside the last submitted frame number.

```cpp
struct DeferredFree {
    uint64_t frame;
    Allocation allocation;
};
```

Add two operations to `DrawableBufferAllocator`.

```cpp
void retire(Allocation allocation);
void reclaim(uint64_t completedFrame);
```

- `retire` queues an allocation against the last submitted frame.
- `reclaim` returns all allocations whose associated frames have completed to TLSF.

Both operations execute on the UI thread.

## 4. Integrate GPU completion tracking

**`rendering/renderer.hpp/.cpp`**

Add an atomic `completedFrame` counter. Initialize both submission and completion counters to zero, with the first submission numbered one.

In `Renderer::draw()`, follow this sequence.

1. Reclaim completed allocations before processing updates.
2. Perform the existing tree update and rendering.
3. Capture the submission number by value in the command buffer completion handler.
4. Record the submission number in `DrawableBufferAllocator` when committing the command buffer.

When execution finishes, the completion handler publishes the submission number to `completedFrame`. The handler never directly interacts with TLSF.

Ensure outstanding GPU work completes before destroying the renderer and allocator.

## 5. Migrate CPU buffer access

| File | Changes |
|---|---|
| `rendering/frame_buffered_buffer.hpp` | Use allocation capacity for resize checks and `data()` for writes. |
| `context/ui_context.cpp` | Initialize the allocator and migrate frame-info writes. |
| `primitives/text.hpp` | Migrate glyph buffer growth, glyph writes, and direct reads of atom and metadata buffers. |

Preserve the existing frame rotation and allocation-relative offsets.

## 6. Migrate GPU bindings

**`primitives/div.hpp`, `primitives/image.hpp`, `primitives/svg.hpp`, `primitives/text.hpp`**

The current bindings assume that each allocation starts at byte zero.

```cpp
encoder->setVertexBuffer(buffer, 0, index);
```

Pass the allocation's byte offset when binding the buffer.

```cpp
encoder->setVertexBuffer(binding.buffer, binding.offset, index);
```

Apply the same change to fragment buffers and indexed drawing.

Glyph metadata offsets remain relative to the beginning of their allocation.

## 7. Verify the migration

- [ ] Multiple allocations can share a single Metal buffer.
- [ ] CPU reads and writes work at nonzero allocation offsets.
- [ ] Vertex, fragment, and index buffer bindings use the correct offsets.
- [ ] Buffer growth preserves existing contents.
- [ ] Deleting a node while previous frames remain in flight keeps its allocations unavailable for reuse.
- [ ] Retired allocations become available for reuse after GPU completion.
- [ ] A failed resize preserves the original allocation.

The existing shaders, layout engine, render tree, fragment storage definitions, and frame rotation should require no structural changes.
