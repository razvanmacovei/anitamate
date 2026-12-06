# AnitaMate redesign brief

Owner: wants the touch-screen UI and the web UI redesigned, inspired by the Meraki espresso machine's round display, but on a light white/latte background like his own app Crema (`~/Repositories/Crema/crema`). The current GaggiMate look ("dark dashboard") is disliked. The redesign must not look like a generic AI template.

## Reference images (seen by the owner and described here; Meraki is a reference, never copied)

1. **Meraki brewing screen, rust variant.** A round display in a black bezel. Background: deep rust/burnt orange (about `#8E3E1E` to `#9A4A24`). Centre: large translucent cream "petals" (overlapping circles arranged like a flower, about 8 petals, cream at low opacity layered over each other) filling most of the disc. Over them, in dark brown: the word **"Espresso"** (medium weight, about 28 px on a ~2" screen) and below it **"32 s | 36 g"**: numbers large, units small and baseline-aligned, a thin vertical bar between the two values. Bottom centre: a thin outlined circle with a small square stop glyph. Left edge: a small chevron "<" for paging. Top: tiny status (temperature "62°" with a small icon).
2. **Meraki grinding screen.** Rust disc. Top: a small number "10" inside a thin pill. Centre: a wide thin horizontal pill holding **"18.3 g"** (light weight, large) with a tiny "Auto / Grind" label at its left. Bottom: a small "Grind" label inside a thin circle. Outline-only shapes, thin strokes, no fills, no boxes.
3. **Meraki white machine, menu.** Rust disc on a white machine. Three outlined circles (thin cream stroke) in a triangle, each with a small line icon (beans, cup, milk) and a tiny label curved or placed under it. Small text at the bottom ("GRIND & ...").

What the owner explicitly likes: **the thin side lines (arcs) on the left and right edges of the round screen**, used as indicators (temperature, pressure) **with no text labels**. Also: big calm numerals, units set small, outline-only controls, warm rust/caramel + cream palette.

## Owner's constraints

- Light background: white / latte, like Crema. Not the current dark background.
- Palette and spirit from Meraki (rust, caramel, cream, near-black ink), typography and calm from Crema.
- Best possible UI/UX. Not generic: no "same rounded cards, soft gradients, dashboard layout".
- Web UI: may be rewritten completely.
- Later (same project): Home Assistant support, Bluetooth scales (owner has a **Eureka Precisa**).

## Decisions taken while the owner was away (night of 2026-12-04), reversible

| # | Question | Decision | Why |
|---|---|---|---|
| 1 | Numerals | Fraunces Soft for hero numerals, Nunito for labels (Crema's fonts, already licensed OFL) | Owner chose these for Crema; ties the two products together |
| 2 | Petals | Our own motif, no copied petals: concentric "crema rings"/bloom drawn from simple circles | Petals are Meraki's identity |
| 3 | Side arcs | Left arc = boiler temperature, right arc = pressure. Thin, no labels, a setpoint tick. Colour by quantity (caramel, roast); state (too hot/cold, over pressure) shown by the arc's position against the tick, alarm colour only for errors | Owner likes them label-free |
| 4 | Hero value during a shot | Weight when a scale is connected, otherwise time; the other value sits beside it as "32 s · 36 g" | Matches the reference |
| 5 | Theme | Light (latte) everywhere; standby dims the panel | Owner asked for light |
| 6 | Screen tech | New hand-written LVGL UI in `src/display/ui/anita/`, EEZ UI kept buildable until parity | EEZ flow bytecode makes structural edits unsafe; EEZ Studio not available |
| 7 | Web scope | Rewrite shell, dashboard, profiles, history, settings, setup; Shot Analyzer and Statistics re-skinned through tokens | Feature parity without rewriting 30k lines overnight |
| 8 | Capacitor app | Left as is | Not in use |
| 9 | Home Assistant | Keep the `/ws` contract frozen so the GaggiMate HACS integration works; fix MQTT discovery bugs | No new protocol needed |
| 10 | Scales | Harden the Eureka Precisa driver first | Owner's scale |

Research reports used for this brief: `docs/design/research/`.
