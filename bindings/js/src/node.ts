import { handlers } from "./events.js";
import { append, create, ElementKind, listen, NodeTag, OperandTag, publishWrites, setProperty, unset, type NodeId } from "./native.js";
import { animations, properties, toOperands, toTransitions } from "./properties.js";
import type { Transition } from "./transition.js";

export interface Node {
    kind: ElementKind;
    props: Record<string, unknown>;
    children: Node[];
    id: NodeId | null;
    hidden: boolean;
}

export const created: Node[] = [];
export const nodes = new Map<number, Node>();

export function applyProp(runtime: bigint, id: NodeId, name: string, value: unknown, transition?: Transition, from?: unknown) {
    const { property } = properties[name];
    const operands = value === undefined || value === null
        ? null
        : toOperands(name, value as string | number | boolean);

    if (operands === null) {
        unset(runtime, id, property);
    } else if (transition) {
        operands.push(
            { tag: OperandTag.Float, value: { floating: transition.duration } },
            { tag: OperandTag.Integer, value: { integer: transition.easing } },
        );
        if (from !== undefined) {
            operands.push(...toOperands(name, from as string | number) ?? []);
        }
        setProperty(runtime, id, animations[name], operands, operands.length);
    } else {
        setProperty(runtime, id, property, operands, operands.length);
    }
}

export function mount(runtime: bigint, node: Node): NodeId {
    const id = create(runtime, node.kind);
    node.id = id;
    created.push(node);

    const startingStyle = node.props.startingStyle as Record<string, unknown> | undefined;
    const transitions = startingStyle && node.props.transition
        ? toTransitions(node.props.transition as string)
        : null;

    for (const [name, value] of Object.entries(node.props)) {
        if (Object.hasOwn(properties, name)) {
            const from = startingStyle?.[name];
            const transition = from === undefined ? undefined : transitions?.get(name);
            applyProp(runtime, id, name, value, transition, from);
        } else if (Object.hasOwn(handlers, name) && value) {
            listen(runtime, id, handlers[name]);
        }
    }

    for (const child of node.children) {
        append(runtime, id, mount(runtime, child));
    }
    node.children = [];

    if (node.hidden) {
        applyProp(runtime, id, "display", "none");
    }

    return id;
}

export function update(runtime: bigint, node: Node, props: Record<string, unknown>) {
    const transitions = props.transition ? toTransitions(props.transition as string) : null;

    for (const name of new Set([...Object.keys(node.props), ...Object.keys(props)])) {
        if (Object.hasOwn(properties, name) && node.props[name] !== props[name]) {
            applyProp(runtime, node.id!, name, props[name], transitions?.get(name));
        } else if (Object.hasOwn(handlers, name) && !node.props[name] && props[name]) {
            listen(runtime, node.id!, handlers[name]);
        }
    }
    node.props = props;
}

export function publish(runtime: bigint) {
    const ids = publishWrites(runtime);
    for (const [i, id] of ids.entries()) {
        const node = created[i];
        node.id = { tag: NodeTag.Known, id };
        if (node.kind !== ElementKind.Text) {
            nodes.set(id, node);
        }
    }
    created.length = 0;
}
