# Runtime / GUI split plan

## Settled design

- The runtime (a thread, or a separate process) talks to the GUI library through the transport (`Log` for the thread case, `Socket` for IPC). Every message is framed as `uint32_t length` (header included) and `uint32_t id`. Acks copy the id.
- The runtime loop is: draw, execute event handlers, publish the accumulated writes.
- A GUI-side message thread arbitrates for the GUI. While frozen it answers reads from a pinned snapshot. On Stop it hands the turn's writes to `update` as one batch (a vector plus an atomic ready signal), waits for `update` to apply them, then sends the acks.
- Reads are answered from a snapshot that `update` publishes through an atomic `shared_ptr`. The message thread loads it once per frozen period.
- Node ids are the only id, and the GUI assigns them. The runtime's binding layer gives out temporary local ids on create, and operations name nodes as `Known` (node id) or `Unknown` (local id). User code never sees local ids.
- The root is always node 0. The GUI creates it at startup, and runtimes append to it.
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
    - The known/unknown layer: create returns a local id, generated however the binding likes, which the create's ack replaces with the node id.
12. **Library and connection setup.**
    - Build the GUI, protocol, transport and C ABI as the `butterfly` shared library. Move GUI startup into `runGui(ConnectionManager&, ConnectionID)` in `src/gui/startup.cpp`. Both launch paths use it to start the message thread once the render tree exists. Remove the renderer's call to `index()`.
    - Expose two startup functions in `include/butterfly.h`.
      - **Shared process.** `bf_run_shared(entry, userdata)` uses `setup_shared()` to connect two threads via `Log`. It calls `runGui` on the main thread and invokes `entry(runtime, userdata)` on the runtime thread. It returns when the GUI exits.
      - **IPC.** `bf_launch_gui()` creates a `socketpair()`, launches `butterfly-gui` with `posix_spawn()` and returns a `BFRuntime*` to the caller. Each process registers its own endpoint with `setup_ipc()`.
    - Only the helper expects a fixed socket descriptor. If either endpoint is fd 3, keep it in the parent. In the child's spawn actions, close the parent endpoint, map the other endpoint to fd 3 with `posix_spawn_file_actions_adddup2`, then close its original descriptor. After spawning, the parent closes its copy of the child endpoint.
    - Build `butterfly-gui` from `src/gui/main.cpp` and link it privately to `butterfly`. Its `main()` just calls `bf_gui_main(3)`. Export that symbol from the library and declare it only in `src/gui/startup.hpp`.
    - Ship `butterfly-gui` and `default.metallib` beside `libbutterfly.dylib`. Resolve both paths relative to the loaded library.
13. **C++ binding and example.**
    - Build NodeBuilder and the C++ runtime together in `bindings/cpp/` as the `butterfly_cpp` static library. Link it to `butterfly` and access the GUI exclusively through `butterfly.h`.
    - Link `example` to `butterfly_cpp`. Its `main()` calls `butterfly::run(index)` from `<butterfly.hpp>`. The binding passes its runtime loop to `bf_run_shared` and uses `index` as the draw callback. Keep `index` and the layout test scenes on NodeBuilder.
14. **Runtime loop and events.**
    - Each iteration calls the draw callback, runs event handlers and publishes the accumulated writes in order.
    - Move handlers from GUI nodes to a runtime-side table keyed by node id. The GUI sends each event with its candidate node ids and handles default scrolling.
15. **Inspector.** Move the inspector onto a small internal runtime inside `butterfly`, so every language gets it. It runs on the GUI side with debug-level access: it passes `messages::Write`s straight to `interpret()` and reads the `RenderTree` directly, with no transport.
