import koffi from "koffi";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";
import { EventType, type KeyboardPayload, type MousePayload, type ScrollPayload, type Size } from "./types.js";

const build = process.env.BUTTERFLY_DEBUG_UI === "1" ? "inspector" : "release";
const library = koffi.load(fileURLToPath(new URL(`../../../build/${build}/libbutterfly.dylib`, import.meta.url)));

export enum NodeTag {
    Known,
    Unknown,
}

export interface NodeId {
    tag: NodeTag;
    id: number;
}

export enum ElementKind {
    Div,
    Text,
    Image,
    Svg,
}

export enum OperandTag {
    Integer,
    Float,
    Size,
    String,
}

export type Operand =
    | { tag: OperandTag.Integer; value: { integer: number } }
    | { tag: OperandTag.Float; value: { floating: number } }
    | { tag: OperandTag.Size; value: { size: Size } }
    | { tag: OperandTag.String; value: { string: string } };

export enum Property {
    Position,
    Display,
    Width,
    MinWidth,
    MaxWidth,
    Height,
    MinHeight,
    MaxHeight,
    AspectRatio,
    Top,
    Right,
    Bottom,
    Left,
    FlexDirection,
    JustifyContent,
    AlignItems,
    FlexWrap,
    AlignContent,
    AlignSelf,
    JustifyItems,
    JustifySelf,
    Overflow,
    Translate,
    Rotate,
    Scale,
    TransformOrigin,
    Opacity,
    Transform,
    PointerEvents,
    TextOverflow,
    TextAlign,
    FlexGrow,
    FlexGap,
    FlexShrink,
    GridTemplateColumns,
    GridTemplateRows,
    GridColumnGap,
    GridRowGap,
    GridColumn,
    GridRow,
    CornerRadius,
    CornerRadiusTopLeft,
    CornerRadiusTopRight,
    CornerRadiusBottomRight,
    CornerRadiusBottomLeft,
    BorderWidth,
    BorderTopWidth,
    BorderRightWidth,
    BorderBottomWidth,
    BorderLeftWidth,
    BorderColor,
    BorderStyle,
    ShadowOffsetX,
    ShadowOffsetY,
    ShadowBlur,
    ShadowSpread,
    ShadowColor,
    ShadowInset,
    Padding,
    PaddingTop,
    PaddingRight,
    PaddingBottom,
    PaddingLeft,
    Margin,
    MarginTop,
    MarginRight,
    MarginBottom,
    MarginLeft,
    ZIndex,
    BackgroundColor,
    Color,
    Font,
    FontSize,
    LineHeight,
    WhiteSpace,
    WordBreak,
    Text,
    Source,
    AnimateWidth,
    AnimateHeight,
    AnimateTranslate,
    AnimateOpacity,
    AnimateBackgroundColor,
    AnimateColor,
    ComputedX,
    ComputedY,
    ComputedWidth,
    ComputedHeight,
    ScrollOffset,
}

koffi.opaque("BFRuntime");

koffi.struct("BFNodeId", {
    tag: "int",
    id: "uint64_t",
});

koffi.struct("BFSize", {
    value: "float",
    unit: "int",
});

koffi.union("BFOperandValue", {
    integer: "int64_t",
    floating: "double",
    size: "BFSize",
    string: "const char*",
});

koffi.struct("BFOperand", {
    tag: "int",
    value: "BFOperandValue",
});

koffi.struct("BFCreatedIds", {
    ids: "const uint64_t*",
    count: "size_t",
});

koffi.struct("BFValue", {
    operands: "const BFOperand*",
    count: "size_t",
});

koffi.struct("BFModifiers", {
    shift: "bool",
    ctrl: "bool",
    alt: "bool",
    meta: "bool",
});

koffi.struct("BFMousePayload", {
    x: "float",
    y: "float",
    button: "int",
    modifiers: "BFModifiers",
});

koffi.struct("BFKeyboardPayload", {
    keyCode: "int",
    modifiers: "BFModifiers",
});

koffi.struct("BFScrollPayload", {
    x: "float",
    y: "float",
    dx: "float",
    dy: "float",
    modifiers: "BFModifiers",
});

koffi.union("BFEventPayload", {
    mouse: "BFMousePayload",
    keyboard: "BFKeyboardPayload",
    scroll: "BFScrollPayload",
});

koffi.struct("BFEvent", {
    type: "int",
    candidates: "const uint64_t*",
    candidateCount: "size_t",
    payload: "BFEventPayload",
});

koffi.struct("BFEvents", {
    events: "const BFEvent*",
    count: "size_t",
});

export interface NativeEvent {
    type: EventType;
    candidates: number[];
    payload: MousePayload | KeyboardPayload | ScrollPayload | null;
}

export const launchGui: () => bigint | null =
    library.func("BFRuntime* bf_launch_gui()");

export const create: (runtime: bigint, kind: ElementKind) => NodeId =
    library.func("BFNodeId bf_create(BFRuntime* runtime, int kind)");

export const setProperty: (runtime: bigint, node: NodeId, property: Property, operands: Operand[], count: number) => void =
    library.func("void bf_set_property(BFRuntime* runtime, BFNodeId node, int property, const BFOperand* operands, size_t count)");

export const unset: (runtime: bigint, node: NodeId, property: Property) => void =
    library.func("void bf_unset(BFRuntime* runtime, BFNodeId node, int property)");

export const append: (runtime: bigint, parent: NodeId, child: NodeId) => void =
    library.func("void bf_append(BFRuntime* runtime, BFNodeId parent, BFNodeId child)");

export const insert: (runtime: bigint, position: NodeId, child: NodeId) => void =
    library.func("void bf_insert(BFRuntime* runtime, BFNodeId position, BFNodeId child)");

export const remove: (runtime: bigint, node: NodeId) => void =
    library.func("void bf_remove(BFRuntime* runtime, BFNodeId node)");

export const listen: (runtime: bigint, node: NodeId, type: EventType) => void =
    library.func("void bf_listen(BFRuntime* runtime, BFNodeId node, int type)");

const bfPublishWrites = library.func("BFCreatedIds bf_publish_writes(BFRuntime* runtime)");

export function publishWrites(runtime: bigint): number[] {
    const { ids, count } = bfPublishWrites(runtime);
    if (count === 0) {
        return [];
    }
    return Array.from(koffi.decode(ids, "uint64_t", count), Number);
}

const bfRead = library.func("BFValue bf_read(BFRuntime* runtime, uint64_t nodeId, int property)");

export function read(runtime: bigint, nodeId: number, property: Property): (number | string | Size)[] {
    const { operands, count } = bfRead(runtime, nodeId, property);
    const values: (number | string | Size)[] = [];

    for (let i = 0; i < count; ++i) {
        const tagOffset = i * koffi.sizeof("BFOperand");
        const valueOffset = tagOffset + koffi.offsetof("BFOperand", "value");
        const tag: OperandTag = koffi.decode(operands, tagOffset, "int");

        switch (tag) {
            case OperandTag.Integer: {
                values.push(Number(koffi.decode(operands, valueOffset, "int64_t")));
                break;
            }
            case OperandTag.Float: {
                values.push(koffi.decode(operands, valueOffset, "double"));
                break;
            }
            case OperandTag.Size: {
                values.push(koffi.decode(operands, valueOffset, "BFSize"));
                break;
            }
            case OperandTag.String: {
                values.push(koffi.decode(operands, valueOffset, "const char*"));
                break;
            }
        }
    }

    return values;
}

const bfWaitEvents = promisify(library.func("BFEvents bf_wait_events(BFRuntime* runtime)").async);

export async function waitEvents(runtime: bigint): Promise<NativeEvent[]> {
    const { events, count } = await bfWaitEvents(runtime) as { events: bigint; count: number };
    const received: NativeEvent[] = [];

    for (let i = 0; i < count; ++i) {
        const offset = i * koffi.sizeof("BFEvent");
        const type: EventType = koffi.decode(events, offset, "int");
        const candidates = koffi.decode(events, offset + koffi.offsetof("BFEvent", "candidates"), "const uint64_t*");
        const candidateCount = koffi.decode(events, offset + koffi.offsetof("BFEvent", "candidateCount"), "size_t");
        const payloadOffset = offset + koffi.offsetof("BFEvent", "payload");
        let payload: NativeEvent["payload"] = null;

        switch (type) {
            case EventType.MouseDown:
            case EventType.MouseUp:
            case EventType.MouseMove:
            case EventType.MouseDrag:
            case EventType.MouseEnter:
            case EventType.MouseLeave:
            case EventType.Click: {
                payload = koffi.decode(events, payloadOffset, "BFMousePayload");
                break;
            }
            case EventType.KeyDown:
            case EventType.KeyUp: {
                payload = koffi.decode(events, payloadOffset, "BFKeyboardPayload");
                break;
            }
            case EventType.ScrollWheel: {
                payload = koffi.decode(events, payloadOffset, "BFScrollPayload");
                break;
            }
            case EventType.Focus:
            case EventType.Blur: {
                break;
            }
        }

        received.push({
            type,
            candidates: Array.from(koffi.decode(candidates, "uint64_t", candidateCount), Number),
            payload,
        });
    }

    return received;
}
