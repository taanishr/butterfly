export enum TokenKind {
    Number,
    Word,
    Hash,
    Comma,
}

export type Token =
    | { kind: TokenKind.Number; value: number; unit: string }
    | { kind: TokenKind.Word; text: string }
    | { kind: TokenKind.Hash; digits: string }
    | { kind: TokenKind.Comma };

function isDigit(char: string): boolean {
    return char >= "0" && char <= "9";
}

function isLetter(char: string): boolean {
    return (char >= "a" && char <= "z") || (char >= "A" && char <= "Z");
}

function isHexDigit(char: string): boolean {
    return isDigit(char) || (char >= "a" && char <= "f") || (char >= "A" && char <= "F");
}

export function tokenize(input: string): Token[] {
    const tokens: Token[] = [];
    let position = 0;

    while (position < input.length) {
        const char = input[position];
        const start = position;

        if (char === " ") {
            position++;
        } else if (char === ",") {
            position++;
            tokens.push({ kind: TokenKind.Comma });
        } else if (isDigit(char) || char === "." || char === "-") {
            position++;
            while (isDigit(input[position]) || input[position] === ".") {
                position++;
            }
            const value = Number(input.slice(start, position));
            if (Number.isNaN(value)) {
                throw new Error(`invalid number at ${start} in "${input}"`);
            }

            const unitStart = position;
            while (isLetter(input[position]) || input[position] === "%") {
                position++;
            }
            tokens.push({ kind: TokenKind.Number, value, unit: input.slice(unitStart, position) });
        } else if (isLetter(char)) {
            while (isLetter(input[position]) || isDigit(input[position]) || input[position] === "-") {
                position++;
            }
            tokens.push({ kind: TokenKind.Word, text: input.slice(start, position) });
        } else if (char === "#") {
            position++;
            while (isHexDigit(input[position])) {
                position++;
            }
            tokens.push({ kind: TokenKind.Hash, digits: input.slice(start + 1, position) });
        } else {
            throw new Error(`unexpected "${char}" at ${start} in "${input}"`);
        }
    }

    return tokens;
}
