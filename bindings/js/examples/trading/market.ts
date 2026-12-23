export interface Candle {
    id: number;
    open: number;
    high: number;
    low: number;
    close: number;
    volume: number;
    trades: number;
}

export interface Trade {
    id: number;
    price: number;
    size: number;
    up: boolean;
}

export interface Level {
    price: number;
    size: number;
    total: number;
}

export interface Instrument {
    symbol: string;
    name: string;
    open: number;
    price: number;
    up: boolean;
    volume: number;
    candles: Candle[];
    trades: Trade[];
    bidSizes: number[];
    askSizes: number[];
}

export type Side = "buy" | "sell";

export interface Order {
    id: number;
    symbol: string;
    side: Side;
    quantity: number;
    price: number;
}

export interface Position {
    symbol: string;
    quantity: number;
    average: number;
}

export const candleCount = 64;
export const depth = 12;
export const tapeLength = 22;
export const tickSize = 0.01;

const tradesPerCandle = 24;

const listings = [
    ["ALDR", "Alder Robotics"], ["BRSK", "Brisk Logistics"], ["CNDL", "Candela Power"], ["DRFT", "Driftwood Media"],
    ["EMBR", "Ember Thermal"], ["FJRD", "Fjord Shipping"], ["GLSS", "Glasshouse Bio"], ["HRTH", "Hearth Foods"],
    ["INKL", "Inkling Labs"], ["JNPR", "Juniper Rail"], ["KLPR", "Kelper Optics"], ["LMNL", "Liminal Games"],
    ["MRSH", "Marsh & Vale"], ["NMBS", "Nimbus Air"], ["OCHR", "Ochre Mining"], ["PLNK", "Plank Homes"],
    ["QRTZ", "Quartz Semi"], ["RVRB", "Reverb Audio"], ["SLTE", "Slate Capital"], ["TNDR", "Tundra Energy"],
    ["UMBR", "Umbra Security"], ["VLVT", "Velvet Retail"], ["WRPT", "Warp & Weft"], ["XYLM", "Xylem Water"],
    ["YRRW", "Yarrow Health"], ["ZPHR", "Zephyr Wind"], ["ASTR", "Aster Pharma"], ["BSLT", "Basalt Cement"],
    ["CRVD", "Corvid Data"], ["DLTA", "Deltaform"], ["ECHO", "Echo Telecom"], ["FLNT", "Flint Tools"],
    ["GRNT", "Granite Trust"], ["HLYX", "Halyx Space"], ["IRIS", "Iris Imaging"], ["KITE", "Kite Mobility"],
    ["LARK", "Lark Travel"], ["MOSS", "Moss Carbon"], ["NOVA", "Novaline"], ["ONYX", "Onyx Motors"],
];

let nextId = 1;

function round(price: number): number {
    return Math.round(price / tickSize) * tickSize;
}

function randomSize(): number {
    return Math.ceil(Math.random() ** 3 * 900) + 1;
}

export class Market {
    instruments: Instrument[];
    orders: Order[] = [];
    fills: Order[] = [];
    positions = new Map<string, Position>();
    cash = 250_000;
    ticks = 0;

    constructor() {
        this.instruments = listings.map(([symbol, name]) => {
            const open = round(12 + Math.random() ** 2 * 480);
            return {
                symbol,
                name,
                open,
                price: open,
                up: true,
                volume: 0,
                candles: [{ id: nextId++, open, high: open, low: open, close: open, volume: 0, trades: 0 }],
                trades: [],
                bidSizes: Array.from({ length: depth }, randomSize),
                askSizes: Array.from({ length: depth }, randomSize),
            };
        });

        for (const instrument of this.instruments) {
            for (let i = 0; i < candleCount * tradesPerCandle; i++) {
                this.trade(instrument);
            }
        }
        this.ticks = 0;
    }

    find(symbol: string): Instrument {
        return this.instruments.find((instrument) => instrument.symbol === symbol)!;
    }

    advance(ticks: number, watched: Instrument) {
        for (let i = 0; i < ticks; i++) {
            const instrument = Math.random() < 0.2
                ? watched
                : this.instruments[Math.floor(Math.random() * this.instruments.length)];
            this.trade(instrument);
            this.match(instrument);
        }
    }

    private trade(instrument: Instrument) {
        const pull = (instrument.open - instrument.price) * 0.0004;
        const step = (Math.random() - 0.5) * instrument.price * 0.0016 + pull;
        const price = Math.max(1, round(instrument.price + step));
        const size = randomSize();

        instrument.up = price === instrument.price ? instrument.up : price > instrument.price;
        instrument.price = price;
        instrument.volume += size;
        this.ticks++;

        instrument.trades.unshift({ id: nextId++, price, size, up: instrument.up });
        instrument.trades.length = Math.min(instrument.trades.length, tapeLength);

        let candle = instrument.candles[instrument.candles.length - 1];
        if (candle.trades === tradesPerCandle) {
            const open = candle.close;
            candle = { id: nextId++, open, high: open, low: open, close: open, volume: 0, trades: 0 };
            instrument.candles.push(candle);
            if (instrument.candles.length > candleCount) {
                instrument.candles.shift();
            }
        }
        candle.trades++;
        candle.high = Math.max(candle.high, price);
        candle.low = Math.min(candle.low, price);
        candle.close = price;
        candle.volume += size;

        instrument.bidSizes[Math.floor(Math.random() * depth)] = randomSize();
        instrument.askSizes[Math.floor(Math.random() * depth)] = randomSize();
    }

    levels(instrument: Instrument, side: Side): Level[] {
        const sizes = side === "buy" ? instrument.bidSizes : instrument.askSizes;
        const direction = side === "buy" ? -1 : 1;
        let total = 0;
        return sizes.map((size, i) => {
            total += size;
            return { price: round(instrument.price + direction * (i + 1) * tickSize), size, total };
        });
    }

    submit(symbol: string, side: Side, quantity: number, price: number) {
        this.orders.unshift({ id: nextId++, symbol, side, quantity, price });
        this.match(this.find(symbol));
    }

    cancel(id: number) {
        this.orders = this.orders.filter((order) => order.id !== id);
    }

    private match(instrument: Instrument) {
        const filled = this.orders.filter((order) => order.symbol === instrument.symbol && (
            order.side === "buy" ? instrument.price <= order.price : instrument.price >= order.price
        ));
        if (filled.length === 0) {
            return;
        }

        this.orders = this.orders.filter((order) => !filled.includes(order));
        for (const order of filled) {
            this.fill(order, instrument.price);
        }
    }

    private fill(order: Order, price: number) {
        const signed = order.side === "buy" ? order.quantity : -order.quantity;
        const held = this.positions.get(order.symbol) ?? { symbol: order.symbol, quantity: 0, average: 0 };
        const quantity = held.quantity + signed;

        let average = held.average;
        if (held.quantity === 0 || Math.sign(held.quantity) !== Math.sign(quantity)) {
            average = price;
        } else if (Math.abs(quantity) > Math.abs(held.quantity)) {
            average = (held.average * held.quantity + price * signed) / quantity;
        }

        if (quantity === 0) {
            this.positions.delete(order.symbol);
        } else {
            this.positions.set(order.symbol, { symbol: order.symbol, quantity, average });
        }
        this.cash -= signed * price;
        this.fills = [{ ...order, price }, ...this.fills].slice(0, 40);
    }

    equity(): number {
        let total = this.cash;
        for (const position of this.positions.values()) {
            total += position.quantity * this.find(position.symbol).price;
        }
        return total;
    }
}
