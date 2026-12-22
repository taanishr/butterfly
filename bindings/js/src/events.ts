import type { NativeEvent } from "./native.js";
import type { Node } from "./node.js";
import { EventType } from "./types.js";

export const handlers: Record<string, EventType> = {
    onMouseDown: EventType.MouseDown,
    onMouseUp: EventType.MouseUp,
    onMouseMove: EventType.MouseMove,
    onMouseDrag: EventType.MouseDrag,
    onMouseEnter: EventType.MouseEnter,
    onMouseLeave: EventType.MouseLeave,
    onClick: EventType.Click,
    onKeyDown: EventType.KeyDown,
    onKeyUp: EventType.KeyUp,
    onFocus: EventType.Focus,
    onBlur: EventType.Blur,
    onScrollWheel: EventType.ScrollWheel,
};

export function dispatch(nodes: Map<number, Node>, { type, candidates, payload }: NativeEvent) {
    let stopped = false;
    const event = {
        type,
        ...payload,
        stopPropagation() {
            stopped = true;
        },
    };

    for (const id of candidates) {
        const handler = nodes.get(id)?.props[`on${EventType[type]}`];
        if (typeof handler === "function") {
            handler(event);
        }
        if (stopped) {
            return;
        }
    }
}
