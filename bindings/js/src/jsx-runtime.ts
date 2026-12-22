import type { JSX as ReactJSX } from "react";
import type { DivProps, ImageProps } from "./props.js";

export { Fragment, jsx, jsxs } from "react/jsx-runtime";

export namespace JSX {
    export type ElementType = ReactJSX.ElementType;
    export type Element = ReactJSX.Element;
    export type ElementClass = ReactJSX.ElementClass;
    export type ElementAttributesProperty = ReactJSX.ElementAttributesProperty;
    export type ElementChildrenAttribute = ReactJSX.ElementChildrenAttribute;
    export type LibraryManagedAttributes<C, P> = ReactJSX.LibraryManagedAttributes<C, P>;
    export type IntrinsicAttributes = ReactJSX.IntrinsicAttributes;
    export type IntrinsicClassAttributes<T> = ReactJSX.IntrinsicClassAttributes<T>;

    export interface IntrinsicElements {
        div: DivProps;
        image: ImageProps;
        svg: ImageProps;
    }
}
