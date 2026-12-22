import { TokenKind, type Token } from "./tokenizer.js";
import type { Transition } from "./transition.js";
import { Unit, type Size } from "./types.js";

export enum ValueKind {
    Size,
    Number,
    Keyword,
    Color,
}

export type Value =
    | { kind: ValueKind.Size; size: Size }
    | { kind: ValueKind.Number; value: number }
    | { kind: ValueKind.Keyword; name: string }
    | { kind: ValueKind.Color; channels: number[] };

function parseNumber(value: number, unit: string): Value {
    switch (unit) {
        case "": {
            return { kind: ValueKind.Number, value };
        }
        case "px": {
            return { kind: ValueKind.Size, size: { value, unit: Unit.Px } };
        }
        case "%": {
            return { kind: ValueKind.Size, size: { value: value / 100, unit: Unit.Percent } };
        }
        case "pt": {
            return { kind: ValueKind.Size, size: { value, unit: Unit.Pt } };
        }
        case "fr": {
            return { kind: ValueKind.Size, size: { value, unit: Unit.Fr } };
        }
        default: {
            throw new Error(`unknown unit "${unit}"`);
        }
    }
}

function parseColor(digits: string): Value {
    if (![3, 4, 6, 8].includes(digits.length)) {
        throw new Error(`invalid color "#${digits}"`);
    }

    const width = digits.length <= 4 ? 1 : 2;
    const channels: number[] = [];
    for (let i = 0; i < digits.length; i += width) {
        const channel = digits.slice(i, i + width);
        channels.push(parseInt(width === 1 ? channel + channel : channel, 16) / 255);
    }
    if (channels.length === 3) {
        channels.push(1);
    }

    return { kind: ValueKind.Color, channels };
}

export function parse(tokens: Token[]): Value[] {
    return tokens.map((token) => {
        switch (token.kind) {
            case TokenKind.Number: {
                return parseNumber(token.value, token.unit);
            }
            case TokenKind.Word: {
                return { kind: ValueKind.Keyword, name: token.text };
            }
            case TokenKind.Hash: {
                return parseColor(token.digits);
            }
            case TokenKind.Comma: {
                throw new Error("unexpected comma");
            }
        }
    });
}

const animatable = new Map([
    ["width", "width"],
    ["height", "height"],
    ["translate", "translate"],
    ["opacity", "opacity"],
    ["background-color", "backgroundColor"],
    ["color", "color"],
]);

const easings = new Map([
    ["linear", 0],
    ["ease-in", 1],
    ["ease-out", 2],
    ["ease-in-out", 3],
    ["ease", 3],
]);

export function parseTransitions(tokens: Token[]): Map<string, Transition> {
    const transitions = new Map<string, Transition>();
    let position = 0;

    while (position < tokens.length) {
        const name = tokens[position++];
        if (name.kind !== TokenKind.Word) {
            throw new Error("expected a property name");
        }
        const property = animatable.get(name.text);
        if (property === undefined) {
            throw new Error(`"${name.text}" can't be animated`);
        }

        const time = tokens[position++];
        if (time?.kind !== TokenKind.Number || (time.unit !== "s" && time.unit !== "ms")) {
            throw new Error(`expected a duration after "${name.text}"`);
        }

        let easing = "ease";
        const next = tokens[position];
        if (next?.kind === TokenKind.Word) {
            easing = next.text;
            position++;
        }
        const curve = easings.get(easing);
        if (curve === undefined) {
            throw new Error(`unknown easing "${easing}"`);
        }

        transitions.set(property, {
            duration: time.unit === "ms" ? time.value / 1000 : time.value,
            easing: curve,
        });

        if (position < tokens.length && tokens[position++].kind !== TokenKind.Comma) {
            throw new Error(`expected a comma after "${name.text}"`);
        }
    }

    return transitions;
}
