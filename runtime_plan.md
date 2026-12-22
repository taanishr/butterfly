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
2. **Property specializations.**
   - `SharedDescriptor` stays as it is. Properties are separate from it.
   - One `apply<Property::X>` specialization per property, next to the interpreter. It changes whatever the property affects (one field, several, or something on the node such as `zIndex` or `animations`) and marks its dirty bits.
   - One plain `switch` on `Property` picks the specialization. `-Wswitch` flags a missing property.
   - `apply` takes the property's real type (`Size` for width, `std::optional<...>` only where the property can be empty, such as `color`, `zIndex` or an animation's `from`).
   - The `switch` case turns the operation's operands into those arguments.
   - Unset calls the same specialization with the default from `SharedDescriptor{}`.
3. **Operation.** The decoded form of each write op, with `Known` or `Unknown` node ids.
   - SetProperty holds the node, the property and a `std::vector<Operand>`.
   - `Operand` is `std::variant<int64_t, double, Size, std::string>`. It stays at these four however many properties are added. Enums are integers, a color is four doubles, grid tracks are a list of `Size`s.
4. **Serialization and deserialization.** Both endpoints share one C++ implementation with one encoder and decoder per operand type. On the GUI side, the message thread decodes incoming messages so `update` never sees bytes.
5. **Element cleanup.**
   - Remove `isInline()`, and use `isReplaced()` at the bidi call site.
   - Add `isLeaf()` to `ElementBase`, implemented from `LeafElement<E>`.
6. **Interpreter.** A `RenderTree` function called only from `update`. It replaces NodeBuilder's mutation code.
   - Create builds the element for its type, registers the node in `nodesById`, and holds it until it's appended.
   - SetProperty and Unset go through the `switch` from step 2.
   - Append, Insert and Remove change `children`, the way NodeBuilder and `removeNode` do today.
   - Local ids are resolved through a hashmap from local id to node id, built while applying the batch.
   - Runtime checks: text against box properties through `getText`, and `isLeaf()` for Append and Insert. A failed check skips the operation and is reported in the ack.
7. **The operation vector and ready signal.**
8. **Integration into `update`.**
   - Drain before the `requiresFrame` and dirty early returns.
   - Hand the created node ids and any failures back to the message thread with the done signal.
9. **Snapshot publishing.** A `Snapshot` struct holding `shared`, `layout`, `transform` and `scrollOffset`, in a map by node id, stored into the atomic `shared_ptr` at the end of `update`.
10. **Message thread loop.**
    - Pin the snapshot for each frozen period and answer reads from it.
    - Collect writes until Stop, then hand them over and set ready.
    - Wait for done, then send the acks.
11. **C ABI.**
    - Create, Append, Insert, Remove and Unset.
    - One setter for all properties, `void set_property(NodeId node, PropertyId property, const Operand* operands, size_t count)`.
    - The C ABI implementation converts between C and C++ representations in both directions.
    - A lookup from property name to number and value type.
    - The known/unknown layer: create returns a local id, generated however the binding likes, which the create's ack replaces with the node id.
12. **Rebuild NodeBuilder on the C ABI.** NodeBuilder stays as the user-facing interface for a shared (C++) runtime, but its methods call the C ABI instead of changing nodes directly. The C ABI is not for user code; `index` and the layout test scenes keep using NodeBuilder.
13. **Connection setup.** A header plus dynamically linked setup code that picks the thread or IPC transport.
14. **Events to the runtime.** Handlers move from the nodes to a runtime-side table keyed by node id. The GUI sends each event with its candidate ids and keeps default scrolling.
