# Runtime / GUI split plan

## Settled design

- The runtime (a thread, or a separate process) talks to the GUI library through the transport (`Log` for the thread case, `Socket` for IPC). Every message is framed as `uint32_t length` (header included) and `uint32_t id`. Acks copy the id.
- The runtime loop is: draw, execute event handlers, publish the accumulated writes.
- A GUI-side message thread arbitrates for the GUI. While frozen it answers reads from a pinned snapshot. On Stop it hands the turn's writes to `update` as one batch (a vector plus an atomic ready signal), waits for `update` to apply them, then sends the acks.
- Reads are answered from a snapshot that `update` publishes through an atomic `shared_ptr`. The message thread loads it once per frozen period.
- Node ids are the only id, and the GUI assigns them. The runtime's binding layer gives out temporary local ids on create, and operations name nodes as `Known` (node id) or `Unknown` (local id). User code never sees local ids.
- Each language binds to a C ABI over this library. Value conversion (for example parsing `"50%"`) belongs to each binding. The ABI takes typed values only.

## Plan

1. **Finalize the protocol.**
   - Ops: Create (element type, local id), SetProperty, Unset, Append(parent, child), Insert(position, child), Remove, Read, Stop.
   - A node id is a `uint8_t` tag (known or local) followed by a `uint64_t`.
   - GUI → runtime: acks (a create's carries its node id, a read's carries the value) and events.
   - `Property` gets a `Count` entry at the end, and its values run from 0 with no gaps.
2. **Property fields.**
   - One `Field<P>` specialization per `Property` value, holding the field, its default, its dirty bits, and an optional custom apply.
   - Properties without a plain field (`Text`, `Animate*`, `aspectRatio`, grouped fields like `border.width`) get an empty specialization with a custom apply.
   - `SharedDescriptor` inherits every `Field<P>` through `make_index_sequence<Count>`, and its own field declarations are removed.
   - When reflection lands, the specializations can be dropped and only the fields kept.
3. **Operation.** The decoded form of each write op, with `Known` or `Unknown` node ids. Decide how SetProperty holds its value: raw bytes, or a typed value.
4. **Serialization and deserialization.** Encode and decode are written once per value type. Property values go through `Field<P>`, using a table built from the same index sequence.
5. **Element cleanup.**
   - Remove `isInline()`, and use `isReplaced()` at the bidi call site.
   - Add `isLeaf()` to `ElementBase`, implemented from `LeafElement<E>`.
6. **Interpreter.** A `RenderTree` function called only from `update`. It replaces NodeBuilder's mutation code.
   - Create builds the element for its type, registers the node in `nodesById`, and holds it until it's appended.
   - SetProperty and Unset go through the `Field<P>` table, which assigns the field and marks its dirty bits, or calls the custom apply.
   - Append, Insert and Remove change `children`, the way NodeBuilder and `removeNode` do today.
   - Local ids are resolved through a hashmap from local id to node id, built while applying the batch.
   - Runtime checks: text against box properties through `getText`, and `isLeaf()` for Append and Insert. A failed check skips the operation and is reported in the ack.
7. **The operation vector and ready signal.**
8. **Integration into `update`.**
   - Drain before the `requiresFrame` and dirty early returns.
   - Hand the created node ids and any failures back to the message thread with the done signal.
9. **Snapshot publishing.** A `Snapshot` struct holding `layout`, `transform` and `scrollOffset`, in a map by node id, stored into the atomic `shared_ptr` at the end of `update`.
10. **Message thread loop.**
    - Pin the snapshot for each frozen period and answer reads from it.
    - Collect writes until Stop, then hand them over and set ready.
    - Wait for done, then send the acks.
11. **C ABI.**
    - Create, Append, Insert, Remove and Unset.
    - One set-property function per value type.
    - A lookup from property name to number and value type.
    - The known/unknown layer: create returns a local id, generated however the binding likes, which the create's ack replaces with the node id.
12. **Rebuild NodeBuilder on the C ABI.** NodeBuilder stays as the user-facing interface for a shared (C++) runtime, but its methods call the C ABI instead of changing nodes directly. The C ABI is not for user code; `index` and the layout test scenes keep using NodeBuilder.
13. **Connection setup.** A header plus dynamically linked setup code that picks the thread or IPC transport.
14. **Events to the runtime.** Handlers move from the nodes to a runtime-side table keyed by node id. The GUI sends each event with its candidate ids and keeps default scrolling.
