import { OperandTag, type Operand } from "./native.js";
import { ValueKind, type Value } from "./parser.js";
import { Unit } from "./types.js";

const sizeKeywords = new Map([
    ["auto", Unit.Auto],
    ["min-content", Unit.MinContent],
    ["max-content", Unit.MaxContent],
    ["fit-content", Unit.FitContent],
]);

export function size(value: Value): Operand {
    switch (value.kind) {
        case ValueKind.Size: {
            return { tag: OperandTag.Size, value: { size: value.size } };
        }
        case ValueKind.Number: {
            return { tag: OperandTag.Size, value: { size: { value: value.value, unit: Unit.Px } } };
        }
        case ValueKind.Keyword: {
            const unit = sizeKeywords.get(value.name);
            if (unit === undefined) {
                throw new Error(`"${value.name}" is not a size`);
            }
            return { tag: OperandTag.Size, value: { size: { value: 0, unit } } };
        }
        case ValueKind.Color: {
            throw new Error("expected a size, got a color");
        }
    }
}

export function float(value: Value): Operand {
    if (value.kind !== ValueKind.Number) {
        throw new Error("expected a number");
    }
    return { tag: OperandTag.Float, value: { floating: value.value } };
}

export function integer(value: Value): Operand {
    if (value.kind !== ValueKind.Number || !Number.isInteger(value.value)) {
        throw new Error("expected an integer");
    }
    return { tag: OperandTag.Integer, value: { integer: value.value } };
}

export function keyword(value: Value, names: string[]): Operand {
    if (value.kind !== ValueKind.Keyword || !names.includes(value.name)) {
        throw new Error(`expected one of: ${names.join(", ")}`);
    }
    return { tag: OperandTag.Integer, value: { integer: names.indexOf(value.name) } };
}

export function text(input: string): Operand {
    return { tag: OperandTag.String, value: { string: input } };
}

export function textOverflow(input: string): Operand[] {
    switch (input) {
        case "clip": {
            return [{ tag: OperandTag.Integer, value: { integer: 0 } }, text("")];
        }
        case "ellipsis": {
            return [{ tag: OperandTag.Integer, value: { integer: 1 } }, text("…")];
        }
        default: {
            return [{ tag: OperandTag.Integer, value: { integer: 2 } }, text(input)];
        }
    }
}

export function color(value: Value): Operand[] {
    if (value.kind !== ValueKind.Color) {
        throw new Error("expected a color");
    }
    return value.channels.map((channel) => ({ tag: OperandTag.Float, value: { floating: channel } }));
}
