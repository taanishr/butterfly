import { render, type Color, type StyleProps } from "butterfly";
import { useState, type ReactNode } from "react";

const Arial = "/System/Library/Fonts/Supplemental/Arial.ttf";
const ArialBold = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";

const background = "#0f1115";
const surface = "#181b21";
const raised = "#242831";
const rule = "#30353f";
const ink = "#eceef2";
const muted = "#8b929e";
const accent = "#5865f2";
const accentHover = "#7682ff";
const green = "#2ec480";
const off = "#484e5a";
const notice = "#28345c";
const clear = "#00000000";

function Span(props: StyleProps & { children: ReactNode }) {
    return <div display="inline" font={Arial} color={ink} {...props} />;
}

function NavItem({ label, active = false }: { label: string; active?: boolean }) {
    const [hovered, setHovered] = useState(false);

    return (
        <div
            width="100%"
            height={36}
            backgroundColor={active || hovered ? raised : clear}
            transition={hovered ? "background-color 0.12s linear" : "background-color 0.2s linear"}
            cornerRadius={8}
            paddingLeft={12}
            display="flex"
            alignItems="center"
            onMouseEnter={() => setHovered(true)}
            onMouseLeave={() => setHovered(false)}
        >
            <Span fontSize="12pt" color={active ? ink : muted} whiteSpace="nowrap" pointerEvents="none">
                {label}
            </Span>
        </div>
    );
}

function Toggle({ label, detail, initial = false }: { label: string; detail: string; initial?: boolean }) {
    const [on, setOn] = useState(initial);

    return (
        <div display="flex" alignItems="center" justifyContent="space-between" paddingTop={14} paddingBottom={14}>
            <div display="flex" flexDirection="column" flexGap={4}>
                <Span font={ArialBold} fontSize="13pt">{label}</Span>
                <Span fontSize="11pt" color={muted}>{detail}</Span>
            </div>
            <div
                width={44}
                height={24}
                backgroundColor={on ? green : off}
                transition="background-color 0.18s linear"
                cornerRadius={12}
                padding={2}
                flexShrink={0}
                onMouseDown={() => setOn((on) => !on)}
            >
                <div
                    width={20}
                    height={20}
                    backgroundColor={ink}
                    cornerRadius={10}
                    translate={on ? "20 0" : "0 0"}
                    transition="translate 0.18s ease-out"
                    pointerEvents="none"
                />
            </div>
        </div>
    );
}

function Button({ label, rest, hover }: { label: string; rest: Color; hover: Color }) {
    const [hovered, setHovered] = useState(false);

    return (
        <div
            width={136}
            height={38}
            backgroundColor={hovered ? hover : rest}
            transition={hovered ? "background-color 0.15s linear" : "background-color 0.2s linear"}
            cornerRadius={8}
            display="flex"
            alignItems="center"
            justifyContent="center"
            onMouseEnter={() => setHovered(true)}
            onMouseLeave={() => setHovered(false)}
        >
            <Span font={ArialBold} fontSize="12pt" pointerEvents="none">{label}</Span>
        </div>
    );
}

function Sidebar() {
    const [expanded, setExpanded] = useState(true);

    return (
        <div
            width={expanded ? 232 : 64}
            transition="width 0.28s ease-in-out"
            backgroundColor={surface}
            flexShrink={0}
            overflow="hidden"
            borderColor={rule}
            borderRightWidth={1}
            padding={16}
            display="flex"
            flexDirection="column"
            flexGap={4}
        >
            <div display="flex" alignItems="center" flexGap={12} marginBottom={16}>
                <div
                    width={32}
                    height={32}
                    backgroundColor={raised}
                    cornerRadius={8}
                    flexShrink={0}
                    display="flex"
                    alignItems="center"
                    justifyContent="center"
                    onMouseDown={() => setExpanded((expanded) => !expanded)}
                >
                    <Span font={ArialBold} fontSize="14pt" pointerEvents="none">≡</Span>
                </div>
                <Span font={ArialBold} fontSize="15pt" whiteSpace="nowrap">butterfly</Span>
            </div>
            <NavItem label="General" />
            <NavItem label="Appearance" active />
            <NavItem label="Rendering" />
            <NavItem label="Shortcuts" />
            <NavItem label="About" />
        </div>
    );
}

function Banner() {
    const [dismissed, setDismissed] = useState(false);

    return (
        <div
            width="100%"
            height={dismissed ? 0 : 44}
            opacity={dismissed ? 0 : 1}
            transition="opacity 0.2s linear, height 0.3s ease-in-out"
            backgroundColor={notice}
            cornerRadius={8}
            overflow="hidden"
            paddingLeft={16}
            flexShrink={0}
            display="flex"
            alignItems="center"
            onMouseDown={() => setDismissed(true)}
        >
            <Span fontSize="12pt" whiteSpace="nowrap" pointerEvents="none">
                Changes are saved automatically. Click to dismiss.
            </Span>
        </div>
    );
}

function Card({ children }: { children: ReactNode }) {
    return (
        <div
            width="100%"
            backgroundColor={surface}
            cornerRadius={12}
            borderColor={rule}
            borderWidth={1}
            paddingLeft={20}
            paddingRight={20}
            display="flex"
            flexDirection="column"
        >
            {children}
        </div>
    );
}

function Advanced() {
    const [open, setOpen] = useState(false);

    return (
        <Card>
            <div
                display="flex"
                alignItems="center"
                justifyContent="space-between"
                paddingTop={14}
                paddingBottom={14}
                onMouseDown={() => setOpen((open) => !open)}
            >
                <Span font={ArialBold} fontSize="13pt" pointerEvents="none">Advanced</Span>
                <Span fontSize="11pt" color={muted} pointerEvents="none">show / hide</Span>
            </div>
            <div
                width="100%"
                height={open ? 136 : 0}
                transition="height 0.3s ease-in-out"
                overflow="hidden"
                flexShrink={0}
                display="flex"
                flexDirection="column"
            >
                <Toggle label="Hardware acceleration" detail="Composite layers and text on the GPU" initial />
                <Toggle label="Phase overlay" detail="Draw per-phase timings over the window" />
            </div>
        </Card>
    );
}

function Settings() {
    return (
        <div width="100%" height="100%" backgroundColor={background} display="flex">
            <Sidebar />
            <div flexGrow={1} padding={40} display="flex" flexDirection="column" flexGap={20}>
                <div display="flex" flexDirection="column" flexGap={6}>
                    <Span font={ArialBold} fontSize="24pt">Appearance</Span>
                    <Span fontSize="13pt" color={muted}>Tune how the window looks and renders.</Span>
                </div>
                <Banner />
                <Card>
                    <Toggle label="Dark mode" detail="Use the dark color scheme everywhere" initial />
                    <Toggle label="Reduce motion" detail="Shorten or skip interface animations" />
                    <Toggle label="Show scrollbars" detail="Always show scrollbars in scroll views" />
                </Card>
                <Advanced />
                <div display="flex" flexGap={12}>
                    <Button label="Save changes" rest={accent} hover={accentHover} />
                    <Button label="Cancel" rest={raised} hover={rule} />
                </div>
            </div>
        </div>
    );
}

render(<Settings />);
