import type { ReactNode } from "react";
import ReactReconciler from "react-reconciler";
import { ConcurrentRoot } from "react-reconciler/constants.js";
import { dispatch } from "./events.js";
import { launchGui, waitEvents } from "./native.js";
import { nodes } from "./node.js";
import { createHostConfig } from "./reconciler.js";

export async function render(element: ReactNode) {
    const runtime = launchGui();
    if (runtime === null) {
        throw new Error("failed to launch the gui");
    }

    const reconciler = ReactReconciler(createHostConfig(runtime));
    const root = reconciler.createContainer(
        runtime,
        ConcurrentRoot,
        null,
        false,
        null,
        "",
        reconciler.defaultOnUncaughtError,
        reconciler.defaultOnCaughtError,
        reconciler.defaultOnRecoverableError,
        () => {},
        null,
    );
    reconciler.updateContainer(element, root);

    while (true) {
        const events = await waitEvents(runtime);
        reconciler.flushSyncFromReconciler(() => {
            for (const event of events) {
                dispatch(nodes, event);
            }
        });
    }
}
