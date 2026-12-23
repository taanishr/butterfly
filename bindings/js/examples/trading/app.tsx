import { render, type Color, type KeyboardEvent, type StyleProps } from "butterfly";
import { memo, useEffect, useInsertionEffect, useLayoutEffect, useRef, useState, type ReactNode } from "react";
import { candleCount, Market, type Candle, type Instrument, type Level, type Side } from "./market.js";

const Sans = "/System/Library/Fonts/Supplemental/Arial.ttf";
const SansBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
const Mono = "/System/Library/Fonts/SFNSMono.ttf";

const background = "#0b0d12";
const surface = "#12151c";
const raised = "#1d222c";
const rule = "#262c38";
const ink = "#e6e9ef";
const muted = "#7d8696";
const accent = "#5b8cff";
const green = "#2ec480";
const red = "#f0506e";

const plotHeight = 300;
const volumeHeight = 56;
const candleWidth = 10;
const sparkBars = 16;

const speeds = [
    { label: "calm", ticks: 20 },
    { label: "busy", ticks: 200 },
    { label: "open", ticks: 2_000 },
    { label: "crash", ticks: 20_000 },
];

const market = new Market();

function money(value: number): string {
    return value.toLocaleString("en-US", { minimumFractionDigits: 2, maximumFractionDigits: 2 });
}

function signed(value: number): string {
    return `${value >= 0 ? "+" : "-"}${money(Math.abs(value))}`;
}

function tone(value: number): Color {
    return value >= 0 ? green : red;
}

function Label({ children, ...style }: StyleProps & { children: string }) {
    return <div font={Sans} fontSize="10pt" color={ink} whiteSpace="nowrap" pointerEvents="none" {...style}>{children}</div>;
}

function Figure({ children, ...style }: StyleProps & { children: string }) {
    return <Label font={Mono} textAlign="right" {...style}>{children}</Label>;
}

function Panel({ title, children, ...style }: StyleProps & { title: string; children: ReactNode }) {
    return (
        <div
            backgroundColor={surface}
            borderColor={rule}
            borderWidth={1}
            cornerRadius={8}
            padding={10}
            display="flex"
            flexDirection="column"
            flexGap={6}
            overflow="hidden"
            {...style}
        >
            <Label font={SansBold} fontSize="9pt" color={muted}>{title}</Label>
            {children}
        </div>
    );
}

function Chip({ label, active, onPress }: { label: string; active: boolean; onPress: () => void }) {
    const [hovered, setHovered] = useState(false);

    return (
        <div
            height={24}
            paddingLeft={10}
            paddingRight={10}
            cornerRadius={6}
            backgroundColor={active ? accent : hovered ? rule : raised}
            transition="background-color 0.12s"
            display="flex"
            alignItems="center"
            onMouseEnter={() => setHovered(true)}
            onMouseLeave={() => setHovered(false)}
            onMouseDown={onPress}
        >
            <Label font={SansBold} fontSize="9pt">{label}</Label>
        </div>
    );
}

const Sparkline = memo(function Sparkline({ heights, color }: { heights: string; color: Color }) {
    return (
        <div width={sparkBars * 3} height={20} display="flex" alignItems="flex-end" flexGap={1} pointerEvents="none">
            {heights.split(",").map((height, i) => (
                <div key={i} width={2} height={Number(height)} backgroundColor={color} />
            ))}
        </div>
    );
});

function sparkHeights({ candles }: Instrument): string {
    const closes = candles.slice(-sparkBars).map((candle) => candle.close);
    const low = Math.min(...closes);
    const range = Math.max(...closes) - low || 1;
    return closes.map((close) => Math.round(2 + ((close - low) / range) * 18)).join(",");
}

interface WatchRowProps {
    symbol: string;
    name: string;
    price: number;
    up: boolean;
    change: number;
    spark: string;
    selected: boolean;
    onSelect: (symbol: string) => void;
}

const WatchRow = memo(function WatchRow({ symbol, name, price, up, change, spark, selected, onSelect }: WatchRowProps) {
    const [hovered, setHovered] = useState(false);

    return (
        <div
            width="100%"
            height={38}
            flexShrink={0}
            paddingLeft={8}
            paddingRight={8}
            cornerRadius={6}
            backgroundColor={selected ? rule : hovered ? raised : surface}
            display="flex"
            alignItems="center"
            justifyContent="space-between"
            onMouseEnter={() => setHovered(true)}
            onMouseLeave={() => setHovered(false)}
            onMouseDown={() => onSelect(symbol)}
        >
            <div width={92} display="flex" flexDirection="column" flexGap={2} pointerEvents="none">
                <Label font={SansBold}>{symbol}</Label>
                <Label fontSize="8pt" color={muted}>{name}</Label>
            </div>
            <Sparkline heights={spark} color={tone(change)} />
            <div width={76} display="flex" flexDirection="column" alignItems="flex-end" flexGap={2} pointerEvents="none">
                <div
                    key={price}
                    cornerRadius={3}
                    paddingLeft={3}
                    paddingRight={3}
                    backgroundColor={up ? "#2ec48000" : "#f0506e00"}
                    startingStyle={{ backgroundColor: up ? "#2ec480a0" : "#f0506ea0" }}
                    transition="background-color 0.5s ease-out"
                >
                    <Figure>{money(price)}</Figure>
                </div>
                <Figure fontSize="8pt" color={tone(change)}>{`${signed(change)}%`}</Figure>
            </div>
        </div>
    );
});

interface CandleColumnProps {
    index: number;
    high: number;
    low: number;
    top: number;
    body: number;
    volume: number;
    color: Color;
    hovered: boolean;
    onHover: (index: number | null) => void;
}

const CandleColumn = memo(function CandleColumn(props: CandleColumnProps) {
    const { index, high, low, top, body, volume, color, hovered, onHover } = props;

    return (
        <div
            position="absolute"
            left={index * candleWidth}
            top={0}
            width={candleWidth}
            height={plotHeight + volumeHeight}
            backgroundColor={hovered ? "#ffffff14" : "#ffffff00"}
            onMouseEnter={() => onHover(index)}
            onMouseLeave={() => onHover(null)}
        >
            <div position="absolute" left={4} top={high} width={1} height={low - high} backgroundColor={color} pointerEvents="none" />
            <div position="absolute" left={1} top={top} width={7} height={body} cornerRadius={1} backgroundColor={color} pointerEvents="none" />
            <div position="absolute" left={1} top={plotHeight + volumeHeight - volume} width={7} height={volume} backgroundColor={color} opacity={0.35} pointerEvents="none" />
        </div>
    );
});

function Chart({ instrument }: { instrument: Instrument }) {
    const [hovered, setHovered] = useState<number | null>(null);
    const { candles, price } = instrument;

    const high = Math.max(...candles.map((candle) => candle.high));
    const low = Math.min(...candles.map((candle) => candle.low));
    const busiest = Math.max(...candles.map((candle) => candle.volume));
    const y = (value: number) => Math.round(8 + ((high - value) / (high - low || 1)) * (plotHeight - 16));

    const shown: Candle = candles[hovered ?? candles.length - 1] ?? candles[candles.length - 1];
    const change = price - instrument.open;

    return (
        <Panel title={instrument.name} flexShrink={0}>
            <div display="flex" alignItems="center" flexGap={14}>
                <Label font={SansBold} fontSize="20pt">{instrument.symbol}</Label>
                <Figure fontSize="20pt" color={instrument.up ? green : red}>{money(price)}</Figure>
                <Figure color={tone(change)}>{`${signed(change)} (${signed((change / instrument.open) * 100)}%)`}</Figure>
            </div>
            <Label font={Mono} fontSize="9pt" color={muted}>
                {`O ${money(shown.open)}  H ${money(shown.high)}  L ${money(shown.low)}  C ${money(shown.close)}  V ${shown.volume}`}
            </Label>
            <div position="relative" width={candleCount * candleWidth + 70} height={plotHeight + volumeHeight}>
                {[0, 1, 2, 3, 4].map((line) => {
                    const value = high - ((high - low) * line) / 4;
                    return (
                        <div key={line} position="absolute" left={0} top={y(value)} width={candleCount * candleWidth} height={1} backgroundColor={rule} pointerEvents="none">
                            <Figure position="absolute" left={candleCount * candleWidth + 8} top={-7} fontSize="9pt" color={muted}>{money(value)}</Figure>
                        </div>
                    );
                })}
                {candles.map((candle, index) => (
                    <CandleColumn
                        key={candle.id}
                        index={index}
                        high={y(candle.high)}
                        low={y(candle.low)}
                        top={y(Math.max(candle.open, candle.close))}
                        body={Math.max(1, Math.abs(y(candle.open) - y(candle.close)))}
                        volume={Math.round((candle.volume / busiest) * (volumeHeight - 8))}
                        color={tone(candle.close - candle.open)}
                        hovered={hovered === index}
                        onHover={setHovered}
                    />
                ))}
                <div position="absolute" left={0} top={y(price)} width={candleCount * candleWidth} height={1} backgroundColor={accent} pointerEvents="none" />
                <div position="absolute" left={candleCount * candleWidth + 4} top={y(price) - 9} height={18} paddingLeft={4} paddingRight={4} cornerRadius={3} backgroundColor={accent} display="flex" alignItems="center" pointerEvents="none">
                    <Figure fontSize="9pt">{money(price)}</Figure>
                </div>
            </div>
        </Panel>
    );
}

function BookSide({ levels, color, onPick }: { levels: Level[]; color: Color; onPick: (price: number) => void }) {
    const deepest = Math.max(...levels.map((level) => level.total));

    return levels.map((level, i) => (
        <div key={i} position="relative" width="100%" height={17} flexShrink={0} onMouseDown={() => onPick(level.price)}>
            <div position="absolute" right={0} top={1} width={Math.round((level.total / deepest) * 240)} height={15} backgroundColor={color} opacity={0.16} pointerEvents="none" />
            <div position="absolute" left={0} top={0} width="100%" height={17} display="flex" alignItems="center" justifyContent="space-between" pointerEvents="none">
                <Figure fontSize="9pt" color={color}>{money(level.price)}</Figure>
                <Figure fontSize="9pt">{String(level.size)}</Figure>
                <Figure fontSize="9pt" color={muted}>{String(level.total)}</Figure>
            </div>
        </div>
    ));
}

function OrderBook({ instrument, onPick }: { instrument: Instrument; onPick: (price: number) => void }) {
    return (
        <Panel title="ORDER BOOK · click a price to use it" width="100%" flexShrink={0} flexGap={0}>
            <BookSide levels={market.levels(instrument, "sell").reverse()} color={red} onPick={onPick} />
            <div height={26} display="flex" alignItems="center" justifyContent="center">
                <Figure fontSize="13pt" color={instrument.up ? green : red}>{money(instrument.price)}</Figure>
            </div>
            <BookSide levels={market.levels(instrument, "buy")} color={green} onPick={onPick} />
        </Panel>
    );
}

const TapeRow = memo(function TapeRow({ price, size, up }: { price: number; size: number; up: boolean }) {
    return (
        <div
            width="100%"
            height={16}
            flexShrink={0}
            display="flex"
            justifyContent="space-between"
            opacity={1}
            startingStyle={{ opacity: 0 }}
            transition="opacity 0.2s"
        >
            <Figure fontSize="9pt" color={up ? green : red}>{money(price)}</Figure>
            <Figure fontSize="9pt">{String(size)}</Figure>
        </div>
    );
});

function Ticket({ instrument, limit, onClear }: { instrument: Instrument; limit: number | null; onClear: () => void }) {
    const [quantity, setQuantity] = useState(100);

    function send(side: Side) {
        market.submit(instrument.symbol, side, quantity, limit ?? instrument.price);
        onClear();
    }

    return (
        <Panel title="ORDER TICKET" width="100%" flexShrink={0} flexGap={10}>
            <div display="flex" flexGap={6}>
                {[10, 100, 500, 1000].map((amount) => (
                    <Chip key={amount} label={String(amount)} active={quantity === amount} onPress={() => setQuantity(amount)} />
                ))}
            </div>
            <div display="flex" alignItems="center" justifyContent="space-between" height={24}>
                <Label color={muted}>{limit === null ? "Market order" : `Limit ${money(limit)}`}</Label>
                {limit !== null && <Chip label="use market" active={false} onPress={onClear} />}
            </div>
            <div display="flex" flexGap={8}>
                {(["buy", "sell"] as const).map((side) => (
                    <div
                        key={side}
                        flexGrow={1}
                        height={34}
                        cornerRadius={6}
                        backgroundColor={side === "buy" ? green : red}
                        display="flex"
                        alignItems="center"
                        justifyContent="center"
                        onMouseDown={() => send(side)}
                    >
                        <Label font={SansBold} fontSize="11pt" color={background}>{side === "buy" ? "Buy" : "Sell"}</Label>
                    </div>
                ))}
            </div>
        </Panel>
    );
}

function Row({ cells, children }: { cells: [string, Color][]; children?: ReactNode }) {
    return (
        <div width="100%" height={24} flexShrink={0} display="flex" alignItems="center" flexGap={8}>
            {cells.map(([text, color], i) => (
                <div key={i} width={104} flexShrink={0}>
                    <Label font={Mono} color={color}>{text}</Label>
                </div>
            ))}
            {children}
        </div>
    );
}

type Tab = "positions" | "orders" | "fills";

function Blotter() {
    const [tab, setTab] = useState<Tab>("positions");
    const counts = { positions: market.positions.size, orders: market.orders.length, fills: market.fills.length };

    return (
        <Panel title="ACCOUNT" flexGrow={1} height={0} minHeight={150}>
            <div display="flex" flexGap={6} flexShrink={0}>
                {(["positions", "orders", "fills"] as const).map((name) => (
                    <Chip key={name} label={`${name} ${counts[name]}`} active={tab === name} onPress={() => setTab(name)} />
                ))}
            </div>
            <div width="100%" flexGrow={1} height={0} overflow="scroll" display="flex" flexDirection="column">
                {tab === "positions" && [...market.positions.values()].map(({ symbol, quantity, average }) => {
                    const { price } = market.find(symbol);
                    const profit = (price - average) * quantity;
                    return (
                        <Row key={symbol} cells={[[symbol, ink], [String(quantity), tone(quantity)], [money(average), muted], [money(price), ink], [signed(profit), tone(profit)]]}>
                            <Chip label="close" active={false} onPress={() => market.submit(symbol, quantity > 0 ? "sell" : "buy", Math.abs(quantity), price)} />
                        </Row>
                    );
                })}
                {tab === "orders" && market.orders.map(({ id, symbol, side, quantity, price }) => (
                    <Row key={id} cells={[[symbol, ink], [side, side === "buy" ? green : red], [String(quantity), ink], [money(price), ink]]}>
                        <Chip label="cancel" active={false} onPress={() => market.cancel(id)} />
                    </Row>
                ))}
                {tab === "fills" && market.fills.map(({ id, symbol, side, quantity, price }) => (
                    <Row key={id} cells={[[symbol, ink], [side, side === "buy" ? green : red], [String(quantity), ink], [money(price), ink]]} />
                ))}
            </div>
        </Panel>
    );
}

interface Stats {
    updates: number;
    ticks: number;
    js: number;
    gui: number;
}

function useStats(): Stats {
    const stats = useRef<Stats>({ updates: 0, ticks: 0, js: 0, gui: 0 });
    const sample = useRef({ since: performance.now(), updates: 0, ticks: 0, js: 0, gui: 0 });
    const started = performance.now();
    let mutated = started;

    useInsertionEffect(() => {
        mutated = performance.now();
    });

    useLayoutEffect(() => {
        const now = performance.now();
        const current = sample.current;
        current.updates++;
        current.js += mutated - started;
        current.gui += now - mutated;

        const elapsed = now - current.since;
        if (elapsed >= 1000) {
            stats.current = {
                updates: (current.updates / elapsed) * 1000,
                ticks: ((market.ticks - current.ticks) / elapsed) * 1000,
                js: current.js / current.updates,
                gui: current.gui / current.updates,
            };
            sample.current = { since: now, updates: 0, ticks: market.ticks, js: 0, gui: 0 };
            if (process.env.STATS) {
                console.log(JSON.stringify(stats.current));
            }
        }
    });

    return stats.current;
}

function Terminal() {
    const [, setFrame] = useState(0);
    const [symbol, setSymbol] = useState(market.instruments[0].symbol);
    const [speed, setSpeed] = useState(Number(process.env.SPEED ?? 1));
    const [paused, setPaused] = useState(false);
    const [limit, setLimit] = useState<number | null>(null);
    const stats = useStats();
    const instrument = market.find(symbol);

    useEffect(() => {
        if (paused) {
            return;
        }

        let last = performance.now();
        let owed = 0;
        const timer = setInterval(() => {
            const now = performance.now();
            owed += (Math.min(now - last, 100) / 1000) * speeds[speed].ticks;
            last = now;

            const ticks = Math.floor(owed);
            if (ticks > 0) {
                owed -= ticks;
                market.advance(ticks, instrument);
                setFrame((frame) => frame + 1);
            }
        }, 8);
        return () => clearInterval(timer);
    }, [paused, speed, instrument]);

    const [select] = useState(() => (next: string) => {
        setSymbol(next);
        setLimit(null);
    });

    function onKeyDown({ keyCode }: KeyboardEvent) {
        const index = market.instruments.indexOf(instrument);
        const count = market.instruments.length;
        if (keyCode === 49) {
            setPaused((paused) => !paused);
        } else if (keyCode === 125) {
            select(market.instruments[(index + 1) % count].symbol);
        } else if (keyCode === 126) {
            select(market.instruments[(index + count - 1) % count].symbol);
        }
    }

    const equity = market.equity();

    return (
        <div width="100%" height="100%" backgroundColor={background} padding={10} display="flex" flexDirection="column" flexGap={10} onKeyDown={onKeyDown}>
            <div width="100%" height={28} flexShrink={0} display="flex" alignItems="center" justifyContent="space-between">
                <div display="flex" alignItems="center" flexGap={6}>
                    <Label font={SansBold} fontSize="13pt" marginRight={10}>butterfly markets</Label>
                    {speeds.map(({ label }, i) => (
                        <Chip key={label} label={label} active={speed === i} onPress={() => setSpeed(i)} />
                    ))}
                    <Chip label={paused ? "resume" : "pause"} active={paused} onPress={() => setPaused(!paused)} />
                </div>
                <Label font={Mono} fontSize="9pt" color={muted}>
                    {`${stats.ticks.toFixed(0)} trades/s   ${stats.updates.toFixed(0)} updates/s   js ${stats.js.toFixed(1)}ms   gui ${stats.gui.toFixed(1)}ms`}
                </Label>
                <div display="flex" alignItems="center" flexGap={12}>
                    <Label color={muted}>Equity</Label>
                    <Figure fontSize="12pt">{money(equity)}</Figure>
                    <Figure color={tone(equity - 250_000)}>{signed(equity - 250_000)}</Figure>
                </div>
            </div>
            <div width="100%" height={0} flexGrow={1} display="flex" flexGap={10}>
                <Panel title="WATCHLIST" width={270} height="100%" flexShrink={0}>
                    <div width="100%" height={0} flexGrow={1} overflow="scroll" display="flex" flexDirection="column" flexGap={2}>
                        {market.instruments.map((entry) => (
                            <WatchRow
                                key={entry.symbol}
                                symbol={entry.symbol}
                                name={entry.name}
                                price={entry.price}
                                up={entry.up}
                                change={((entry.price - entry.open) / entry.open) * 100}
                                spark={sparkHeights(entry)}
                                selected={entry.symbol === symbol}
                                onSelect={select}
                            />
                        ))}
                    </div>
                </Panel>
                <div width={0} height="100%" flexGrow={1} display="flex" flexDirection="column" flexGap={10}>
                    <Chart instrument={instrument} />
                    <Blotter />
                </div>
                <div width={270} height="100%" flexShrink={0} display="flex" flexDirection="column" flexGap={10}>
                    <Ticket instrument={instrument} limit={limit} onClear={() => setLimit(null)} />
                    <OrderBook instrument={instrument} onPick={setLimit} />
                    <Panel title="TRADES" width="100%" height={0} flexGrow={1} flexGap={0}>
                        {instrument.trades.map((trade) => (
                            <TapeRow key={trade.id} price={trade.price} size={trade.size} up={trade.up} />
                        ))}
                    </Panel>
                </div>
            </div>
        </div>
    );
}

render(<Terminal />);
