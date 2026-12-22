import { createContext } from "react";
import { DefaultEventPriority, NoEventPriority } from "react-reconciler/constants.js";
import { append, ElementKind, insert, NodeTag, remove, type NodeId } from "./native.js";
import { applyProp, mount, nodes, publish, update, type Node } from "./node.js";

type Type = "div" | "image" | "svg";
type Props = Record<string, unknown>;

const kinds: Record<Type, ElementKind> = {
    div: ElementKind.Div,
    image: ElementKind.Image,
    svg: ElementKind.Svg,
};

const root: NodeId = { tag: NodeTag.Known, id: 0 };

export function createHostConfig(runtime: bigint) {
    let updatePriority = NoEventPriority;

    function hide(node: Node) {
        node.hidden = true;
        if (node.id) {
            applyProp(runtime, node.id, "display", "none");
        }
    }

    function unhide(node: Node) {
        node.hidden = false;
        if (node.id) {
            applyProp(runtime, node.id, "display", node.props.display);
        }
    }

    return {
        createInstance(type: Type, props: Props): Node {
            return { kind: kinds[type], props, children: [], id: null, hidden: false };
        },
        createTextInstance(text: string): Node {
            return { kind: ElementKind.Text, props: { text }, children: [], id: null, hidden: false };
        },
        appendInitialChild(parent: Node, child: Node) {
            parent.children.push(child);
        },

        appendChild(parent: Node, child: Node) {
            append(runtime, parent.id!, child.id ?? mount(runtime, child));
        },
        appendChildToContainer(_container: unknown, child: Node) {
            append(runtime, root, child.id ?? mount(runtime, child));
        },
        insertBefore(_parent: Node, child: Node, position: Node) {
            insert(runtime, position.id!, child.id ?? mount(runtime, child));
        },
        insertInContainerBefore(_container: unknown, child: Node, position: Node) {
            insert(runtime, position.id!, child.id ?? mount(runtime, child));
        },
        removeChild(_parent: Node, child: Node) {
            remove(runtime, child.id!);
        },
        removeChildFromContainer(_container: unknown, child: Node) {
            remove(runtime, child.id!);
        },
        commitUpdate(node: Node, _type: Type, _previous: Props, props: Props) {
            update(runtime, node, props);
        },
        commitTextUpdate(node: Node, _previous: string, text: string) {
            update(runtime, node, { text });
        },
        resetAfterCommit() {
            publish(runtime);
        },
        hideInstance: hide,
        hideTextInstance: hide,
        unhideInstance: unhide,
        unhideTextInstance: unhide,

        supportsMutation: true,
        supportsPersistence: false,
        supportsHydration: false,
        isPrimaryRenderer: true,
        rendererVersion: "0.0.0",
        rendererPackageName: "butterfly",
        extraDevToolsConfig: null,
        NotPendingTransition: null,
        HostTransitionContext: createContext(null),

        getPublicInstance: (node: Node) => node,
        getRootHostContext: () => ({}),
        getChildHostContext: (parent: object) => parent,
        shouldSetTextContent: () => false,
        finalizeInitialChildren: () => false,
        prepareForCommit: () => null,
        preparePortalMount() {},
        clearContainer() {},
        detachDeletedInstance(node: Node) {
            nodes.delete(node.id!.id);
        },

        scheduleTimeout: setTimeout,
        cancelTimeout: clearTimeout,
        noTimeout: -1,
        supportsMicrotasks: true,
        scheduleMicrotask: queueMicrotask,

        setCurrentUpdatePriority(priority: number) {
            updatePriority = priority;
        },
        getCurrentUpdatePriority: () => updatePriority,
        resolveUpdatePriority: () => updatePriority || DefaultEventPriority,
        shouldAttemptEagerTransition: () => false,
        trackSchedulerEvent() {},
        resolveEventType: () => null,
        resolveEventTimeStamp: () => -1.1,
        requestPostPaintCallback() {},
        bindToConsole: (method: "log" | "warn" | "error", args: unknown[]) => console[method].bind(console, ...args),

        maySuspendCommit: () => false,
        maySuspendCommitOnUpdate: () => false,
        maySuspendCommitInSyncRender: () => false,
        preloadInstance: () => true,
        startSuspendingCommit: () => null,
        suspendInstance() {},
        suspendOnActiveViewTransition() {},
        waitForCommitToBeReady: () => null,
        getSuspendedCommitReason: () => null,

        getInstanceFromNode: () => null,
        beforeActiveInstanceBlur() {},
        afterActiveInstanceBlur() {},
        prepareScopeUpdate() {},
        getInstanceFromScope: () => null,
        resetFormInstance() {},
    };
}
