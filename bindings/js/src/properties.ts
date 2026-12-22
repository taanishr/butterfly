import { Property, type Operand } from "./native.js";
import { color, float, integer, keyword, size, text, textOverflow } from "./operands.js";
import { parse, parseTransitions, ValueKind, type Value } from "./parser.js";
import { tokenize } from "./tokenizer.js";
import type { Transition } from "./transition.js";

interface ParsedDefinition {
    property: Property;
    count?: number;
    lower: (values: Value[]) => Operand[];
}

interface TextDefinition {
    property: Property;
    lowerText: (input: string) => Operand[];
}

export const properties: Record<string, ParsedDefinition | TextDefinition> = {
    text: { property: Property.Text, lowerText: (input) => [text(input)] },
    font: { property: Property.Font, lowerText: (input) => [text(input)] },
    source: { property: Property.Source, lowerText: (input) => [text(input)] },
    textOverflow: { property: Property.TextOverflow, lowerText: textOverflow },

    width: { property: Property.Width, count: 1, lower: ([value]) => [size(value)] },
    minWidth: { property: Property.MinWidth, count: 1, lower: ([value]) => [size(value)] },
    maxWidth: { property: Property.MaxWidth, count: 1, lower: ([value]) => [size(value)] },
    height: { property: Property.Height, count: 1, lower: ([value]) => [size(value)] },
    minHeight: { property: Property.MinHeight, count: 1, lower: ([value]) => [size(value)] },
    maxHeight: { property: Property.MaxHeight, count: 1, lower: ([value]) => [size(value)] },
    top: { property: Property.Top, count: 1, lower: ([value]) => [size(value)] },
    right: { property: Property.Right, count: 1, lower: ([value]) => [size(value)] },
    bottom: { property: Property.Bottom, count: 1, lower: ([value]) => [size(value)] },
    left: { property: Property.Left, count: 1, lower: ([value]) => [size(value)] },
    flexGrow: { property: Property.FlexGrow, count: 1, lower: ([value]) => [size(value)] },
    flexShrink: { property: Property.FlexShrink, count: 1, lower: ([value]) => [size(value)] },
    flexGap: { property: Property.FlexGap, count: 1, lower: ([value]) => [size(value)] },
    gridColumnGap: { property: Property.GridColumnGap, count: 1, lower: ([value]) => [size(value)] },
    gridRowGap: { property: Property.GridRowGap, count: 1, lower: ([value]) => [size(value)] },
    cornerRadius: { property: Property.CornerRadius, count: 1, lower: ([value]) => [size(value)] },
    cornerRadiusTopLeft: { property: Property.CornerRadiusTopLeft, count: 1, lower: ([value]) => [size(value)] },
    cornerRadiusTopRight: { property: Property.CornerRadiusTopRight, count: 1, lower: ([value]) => [size(value)] },
    cornerRadiusBottomRight: { property: Property.CornerRadiusBottomRight, count: 1, lower: ([value]) => [size(value)] },
    cornerRadiusBottomLeft: { property: Property.CornerRadiusBottomLeft, count: 1, lower: ([value]) => [size(value)] },
    borderWidth: { property: Property.BorderWidth, count: 1, lower: ([value]) => [size(value)] },
    borderTopWidth: { property: Property.BorderTopWidth, count: 1, lower: ([value]) => [size(value)] },
    borderRightWidth: { property: Property.BorderRightWidth, count: 1, lower: ([value]) => [size(value)] },
    borderBottomWidth: { property: Property.BorderBottomWidth, count: 1, lower: ([value]) => [size(value)] },
    borderLeftWidth: { property: Property.BorderLeftWidth, count: 1, lower: ([value]) => [size(value)] },
    shadowOffsetX: { property: Property.ShadowOffsetX, count: 1, lower: ([value]) => [size(value)] },
    shadowOffsetY: { property: Property.ShadowOffsetY, count: 1, lower: ([value]) => [size(value)] },
    shadowBlur: { property: Property.ShadowBlur, count: 1, lower: ([value]) => [size(value)] },
    shadowSpread: { property: Property.ShadowSpread, count: 1, lower: ([value]) => [size(value)] },
    padding: { property: Property.Padding, count: 1, lower: ([value]) => [size(value)] },
    paddingTop: { property: Property.PaddingTop, count: 1, lower: ([value]) => [size(value)] },
    paddingRight: { property: Property.PaddingRight, count: 1, lower: ([value]) => [size(value)] },
    paddingBottom: { property: Property.PaddingBottom, count: 1, lower: ([value]) => [size(value)] },
    paddingLeft: { property: Property.PaddingLeft, count: 1, lower: ([value]) => [size(value)] },
    margin: { property: Property.Margin, count: 1, lower: ([value]) => [size(value)] },
    marginTop: { property: Property.MarginTop, count: 1, lower: ([value]) => [size(value)] },
    marginRight: { property: Property.MarginRight, count: 1, lower: ([value]) => [size(value)] },
    marginBottom: { property: Property.MarginBottom, count: 1, lower: ([value]) => [size(value)] },
    marginLeft: { property: Property.MarginLeft, count: 1, lower: ([value]) => [size(value)] },
    fontSize: { property: Property.FontSize, count: 1, lower: ([value]) => [size(value)] },
    transformOrigin: { property: Property.TransformOrigin, count: 2, lower: (values) => values.map(size) },
    gridTemplateColumns: { property: Property.GridTemplateColumns, lower: (values) => values.map(size) },
    gridTemplateRows: { property: Property.GridTemplateRows, lower: (values) => values.map(size) },

    opacity: { property: Property.Opacity, count: 1, lower: ([value]) => [float(value)] },
    rotate: { property: Property.Rotate, count: 1, lower: ([value]) => [float(value)] },
    lineHeight: { property: Property.LineHeight, count: 1, lower: ([value]) => [float(value)] },
    aspectRatio: { property: Property.AspectRatio, count: 2, lower: (values) => values.map(float) },
    translate: { property: Property.Translate, count: 2, lower: (values) => values.map(float) },
    scale: { property: Property.Scale, count: 2, lower: (values) => values.map(float) },
    transform: { property: Property.Transform, count: 9, lower: (values) => values.map(float) },

    zIndex: { property: Property.ZIndex, count: 1, lower: ([value]) => [integer(value)] },
    gridColumn: { property: Property.GridColumn, count: 2, lower: (values) => values.map(integer) },
    gridRow: { property: Property.GridRow, count: 2, lower: (values) => values.map(integer) },

    backgroundColor: { property: Property.BackgroundColor, count: 1, lower: ([value]) => color(value) },
    color: { property: Property.Color, count: 1, lower: ([value]) => color(value) },
    borderColor: { property: Property.BorderColor, count: 1, lower: ([value]) => color(value) },
    shadowColor: { property: Property.ShadowColor, count: 1, lower: ([value]) => color(value) },

    position: {
        property: Property.Position,
        count: 1,
        lower: ([value]) => [keyword(value, ["absolute", "fixed", "static", "relative", "sticky"])],
    },
    display: {
        property: Property.Display,
        count: 1,
        lower: ([value]) => [keyword(value, ["block", "inline", "flex", "grid", "none"])],
    },
    flexDirection: {
        property: Property.FlexDirection,
        count: 1,
        lower: ([value]) => [keyword(value, ["row", "column", "row-reverse", "column-reverse"])],
    },
    justifyContent: {
        property: Property.JustifyContent,
        count: 1,
        lower: ([value]) => [keyword(value, [
            "flex-start",
            "flex-end",
            "center",
            "space-between",
            "space-around",
            "space-evenly",
            "normal",
            "stretch",
            "start",
            "end",
        ])],
    },
    alignItems: {
        property: Property.AlignItems,
        count: 1,
        lower: ([value]) => [keyword(value, ["stretch", "flex-start", "flex-end", "center"])],
    },
    flexWrap: {
        property: Property.FlexWrap,
        count: 1,
        lower: ([value]) => [keyword(value, ["nowrap", "wrap", "wrap-reverse"])],
    },
    alignContent: {
        property: Property.AlignContent,
        count: 1,
        lower: ([value]) => [keyword(value, [
            "stretch",
            "flex-start",
            "flex-end",
            "center",
            "space-between",
            "space-around",
            "space-evenly",
            "normal",
            "start",
            "end",
        ])],
    },
    alignSelf: {
        property: Property.AlignSelf,
        count: 1,
        lower: ([value]) => [keyword(value, ["auto", "stretch", "flex-start", "flex-end", "center"])],
    },
    justifyItems: {
        property: Property.JustifyItems,
        count: 1,
        lower: ([value]) => [keyword(value, ["stretch", "start", "end", "center"])],
    },
    justifySelf: {
        property: Property.JustifySelf,
        count: 1,
        lower: ([value]) => [keyword(value, ["auto", "stretch", "start", "end", "center"])],
    },
    overflow: {
        property: Property.Overflow,
        count: 1,
        lower: ([value]) => [keyword(value, ["visible", "hidden", "scroll"])],
    },
    pointerEvents: {
        property: Property.PointerEvents,
        count: 1,
        lower: ([value]) => [keyword(value, ["auto", "none"])],
    },
    textAlign: {
        property: Property.TextAlign,
        count: 1,
        lower: ([value]) => [keyword(value, ["start", "left", "center", "right"])],
    },
    borderStyle: {
        property: Property.BorderStyle,
        count: 1,
        lower: ([value]) => [keyword(value, ["solid", "dashed", "dotted", "double"])],
    },
    whiteSpace: {
        property: Property.WhiteSpace,
        count: 1,
        lower: ([value]) => [keyword(value, ["normal", "nowrap", "pre", "pre-wrap"])],
    },
    shadowInset: {
        property: Property.ShadowInset,
        count: 1,
        lower: ([value]) => [keyword(value, ["false", "true"])],
    },
    wordBreak: {
        property: Property.WordBreak,
        count: 1,
        lower: ([value]) => [keyword(value, ["normal", "break-all"])],
    },
};

export const animations: Record<string, Property> = {
    width: Property.AnimateWidth,
    height: Property.AnimateHeight,
    translate: Property.AnimateTranslate,
    opacity: Property.AnimateOpacity,
    backgroundColor: Property.AnimateBackgroundColor,
    color: Property.AnimateColor,
};

export function toTransitions(input: string): Map<string, Transition> {
    try {
        return parseTransitions(tokenize(input));
    } catch (error) {
        console.error(`ignoring transition="${input}": ${(error as Error).message}`);
        return new Map();
    }
}

export function toOperands(name: string, input: string | number | boolean): Operand[] | null {
    const definition = properties[name];
    if ("lowerText" in definition) {
        return definition.lowerText(String(input));
    }

    const { count, lower } = definition;
    try {
        const values: Value[] = typeof input === "number"
            ? [{ kind: ValueKind.Number, value: input }]
            : parse(tokenize(String(input)));
        if (count !== undefined && values.length !== count) {
            throw new Error(`expected ${count} value(s), got ${values.length}`);
        }
        return lower(values);
    } catch (error) {
        console.error(`ignoring ${name}="${input}": ${(error as Error).message}`);
        return null;
    }
}
