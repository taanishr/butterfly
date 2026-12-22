export enum Unit {
    Px,
    Percent,
    Auto,
    Pt,
    Fr,
    MinContent,
    MaxContent,
    FitContent,
}

export interface Size {
    value: number;
    unit: Unit;
}

export enum EventType {
    MouseDown,
    MouseUp,
    MouseMove,
    MouseDrag,
    MouseEnter,
    MouseLeave,
    Click,
    KeyDown,
    KeyUp,
    Focus,
    Blur,
    ScrollWheel,
}

export enum MouseButton {
    None,
    Left,
    Middle,
    Right,
}

export interface Modifiers {
    shift: boolean;
    ctrl: boolean;
    alt: boolean;
    meta: boolean;
}

export interface MousePayload {
    x: number;
    y: number;
    button: MouseButton;
    modifiers: Modifiers;
}

export interface KeyboardPayload {
    keyCode: number;
    modifiers: Modifiers;
}

export interface ScrollPayload {
    x: number;
    y: number;
    dx: number;
    dy: number;
    modifiers: Modifiers;
}
