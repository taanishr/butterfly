import type { Attributes, ReactNode } from "react";
import type { EventType, KeyboardPayload, MousePayload, ScrollPayload } from "./types.js";

export type Length =
    | number
    | `${number}px`
    | `${number}%`
    | `${number}pt`
    | `${number}fr`
    | "auto"
    | "min-content"
    | "max-content"
    | "fit-content";

export type Color = `#${string}`;
export type Pair = `${number} ${number}`;

export interface StyleProps {
    position?: "absolute" | "fixed" | "static" | "relative" | "sticky";
    display?: "block" | "inline" | "flex" | "grid" | "none";
    width?: Length;
    minWidth?: Length;
    maxWidth?: Length;
    height?: Length;
    minHeight?: Length;
    maxHeight?: Length;
    aspectRatio?: Pair;
    top?: Length;
    right?: Length;
    bottom?: Length;
    left?: Length;
    overflow?: "visible" | "hidden" | "scroll";
    zIndex?: number;
    pointerEvents?: "auto" | "none";

    flexDirection?: "row" | "column" | "row-reverse" | "column-reverse";
    flexWrap?: "nowrap" | "wrap" | "wrap-reverse";
    flexGrow?: Length;
    flexShrink?: Length;
    flexGap?: Length;
    justifyContent?:
        | "flex-start"
        | "flex-end"
        | "center"
        | "space-between"
        | "space-around"
        | "space-evenly"
        | "normal"
        | "stretch"
        | "start"
        | "end";
    alignItems?: "stretch" | "flex-start" | "flex-end" | "center";
    alignContent?:
        | "stretch"
        | "flex-start"
        | "flex-end"
        | "center"
        | "space-between"
        | "space-around"
        | "space-evenly"
        | "normal"
        | "start"
        | "end";
    alignSelf?: "auto" | "stretch" | "flex-start" | "flex-end" | "center";
    justifyItems?: "stretch" | "start" | "end" | "center";
    justifySelf?: "auto" | "stretch" | "start" | "end" | "center";

    gridTemplateColumns?: string;
    gridTemplateRows?: string;
    gridColumnGap?: Length;
    gridRowGap?: Length;
    gridColumn?: Pair;
    gridRow?: Pair;

    padding?: Length;
    paddingTop?: Length;
    paddingRight?: Length;
    paddingBottom?: Length;
    paddingLeft?: Length;
    margin?: Length;
    marginTop?: Length;
    marginRight?: Length;
    marginBottom?: Length;
    marginLeft?: Length;

    translate?: Pair;
    rotate?: number;
    scale?: Pair;
    transformOrigin?: string;
    transform?: string;
    opacity?: number;

    backgroundColor?: Color;
    cornerRadius?: Length;
    cornerRadiusTopLeft?: Length;
    cornerRadiusTopRight?: Length;
    cornerRadiusBottomRight?: Length;
    cornerRadiusBottomLeft?: Length;
    borderWidth?: Length;
    borderTopWidth?: Length;
    borderRightWidth?: Length;
    borderBottomWidth?: Length;
    borderLeftWidth?: Length;
    borderColor?: Color;
    borderStyle?: "solid" | "dashed" | "dotted" | "double";
    shadowOffsetX?: Length;
    shadowOffsetY?: Length;
    shadowBlur?: Length;
    shadowSpread?: Length;
    shadowColor?: Color;
    shadowInset?: boolean;

    color?: Color;
    font?: string;
    fontSize?: Length;
    lineHeight?: number;
    whiteSpace?: "normal" | "nowrap" | "pre" | "pre-wrap";
    wordBreak?: "normal" | "break-all";
    textAlign?: "start" | "left" | "center" | "right";
    textOverflow?: string;

    transition?: string;
    startingStyle?: Pick<StyleProps, "width" | "height" | "translate" | "opacity" | "backgroundColor" | "color">;
}

interface BaseEvent {
    type: EventType;
    stopPropagation(): void;
}

export type MouseEvent = BaseEvent & MousePayload;
export type KeyboardEvent = BaseEvent & KeyboardPayload;
export type ScrollEvent = BaseEvent & ScrollPayload;
export type FocusEvent = BaseEvent;

export interface EventProps {
    onMouseDown?: (event: MouseEvent) => void;
    onMouseUp?: (event: MouseEvent) => void;
    onMouseMove?: (event: MouseEvent) => void;
    onMouseDrag?: (event: MouseEvent) => void;
    onMouseEnter?: (event: MouseEvent) => void;
    onMouseLeave?: (event: MouseEvent) => void;
    onClick?: (event: MouseEvent) => void;
    onKeyDown?: (event: KeyboardEvent) => void;
    onKeyUp?: (event: KeyboardEvent) => void;
    onFocus?: (event: FocusEvent) => void;
    onBlur?: (event: FocusEvent) => void;
    onScrollWheel?: (event: ScrollEvent) => void;
}

export interface DivProps extends StyleProps, EventProps, Attributes {
    children?: ReactNode;
}

export interface ImageProps extends StyleProps, EventProps, Attributes {
    source: string;
}
