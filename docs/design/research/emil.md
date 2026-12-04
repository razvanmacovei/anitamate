## Research: emilkowalski/skills for the AnitaMate redesign (read-only, nothing modified)

Raw copies of every upstream .md file are in /private/tmp/claude-501/s/319674302753/scratchpad/research/emil/ (README.md, ui-cheatsheet.md, performance-cheatsheet.md, skills/*/SKILL.md plus their RECIPES/STANDARDS/PICKER/CATALOG files). I fetched them with `gh api` from repos/emilkowalski/skills at HEAD.

### 1. Skills in the repo (21) and local install status

The local copies live in ~/.agents/skills/<name>/SKILL.md. They are symlinked from ~/.claude/skills/<name>. ~/.agents/.skill-lock.json records `emilkowalski/skills` as their source, installed 2026-05 to 2026-10-30.

| Skill | What it does | Installed locally? |
|---|---|---|
| emil-design-eng | Core philosophy: polish, easing, durations, press states, clip-path, gestures, performance, a11y, review checklist | Yes: ~/.claude/skills/emil-design-eng -> ~/.agents/skills/emil-design-eng (older: 68 lines differ from upstream) |
| animate | Builds one animation in a fixed order (animate at all? purpose, tool, properties, curve/duration, interrupt, exit) and has a "Never Ship" table | Yes: ~/.agents/skills/animate (differs from upstream) |
| animate-expo | Same bar for React Native/Expo | Yes: ~/.agents/skills/animate-expo |
| review-animations (+STANDARDS.md) | Strict motion review: "default to flagging; approval is earned" | Yes: ~/.agents/skills/review-animations (older: 29 lines differ) |
| improve-animations | Read-only audit of a codebase, outputs plans for agents to execute | Yes: ~/.agents/skills/improve-animations |
| find-animation-opportunities | Read-only: proposes motion with exact values | Yes: ~/.agents/skills/find-animation-opportunities |
| remove-animations | Only removes motion | Yes: ~/.agents/skills/remove-animations |
| animation-performance | Frame budget, composite-only properties | Yes: ~/.agents/skills/animation-performance |
| animation-vocabulary | Names for motion effects | Yes: ~/.agents/skills/animation-vocabulary |
| apple-design | Apple HIG/WWDC motion, materials, typography, 8 design foundations | Yes: ~/.claude/skills/apple-design -> ~/.agents/skills/apple-design |
| break-ui (+CATALOG.md) | Worst-case data stress test behind a toggle | Yes: ~/.agents/skills/break-ui |
| prototype (+PICKER.md) | **3 to 5 genuinely different variants behind a live picker, then promote one** | Yes: ~/.agents/skills/prototype (6 lines differ) |
| mobile-native | Makes a web app feel native on a phone (hover, 100vh, safe areas, tap delay) | Yes: ~/.agents/skills/mobile-native |
| pick-ui-library | Curated list of libraries | Yes: ~/.agents/skills/pick-ui-library |
| ask-sonner | Guide to the Sonner toast library | Yes: ~/.agents/skills/ask-sonner |
| write-swift | Modern Swift | Yes: ~/.agents/skills/write-swift |
| choreograph | Coordinates several elements that animate together | **No** |
| gestures | Drag, swipe and sheets with 1:1 tracking | **No** |
| fix-layout-shift (+scripts/shifts.cjs) | Finds and fixes layout shift, with before/after video | **No** |
| learn-taste | Turns the session's design corrections into DESIGN.md rules | **No** |
| ask-emil | Routes you to the right skill | **No** |

Every installed copy differs from upstream HEAD, so the local versions are older snapshots. To update or add the missing five: `npx skills@latest add emilkowalski/skills`, or `/plugin marketplace add emilkowalski/skills` then `/plugin install emil@emilkowalski`. Neither is done; the plugin is not in ~/.claude/plugins.

Other related skills already installed locally:
- frontend-design plugin: ~/.claude/plugins/cache/claude-plugins-official/frontend-design/1.1.1/skills/frontend-design/SKILL.md. It has the most explicit anti-slop list (quoted in section 4).
- ~/.agents/skills/make-interfaces-feel-better: concentric radius, optical alignment, shadows over borders, tabular numbers.
- ~/.agents/skills/design-an-interface: Matt Pocock's "design it twice" with 3+ parallel subagents. It is for API/module design, not visuals.
- ~/.agents/skills/ui-ux-pro-max.

### 2. The "concept -> three directions -> design -> render -> critique -> refine" workflow

**No skill in emilkowalski/skills implements that exact workflow.** The pasted article describes someone else's skill: concept metaphor first, iPhone renders with Apple fonts, an AI-slop critique pass. Its author and repo are unverified, and it is not in this repo.

The closest matches:
- **prototype** (Emil). Phases: Scope (one piece per run) -> Recon (stack, tokens, personality, context) -> Choose directions -> Build picker harness -> Verify and hand off -> Promote on selection.
  - Default is 3 variants (up to 5). Each has a name such as "Quiet", "Editorial" or "Playful", never "Option A/B". Each has a stated axis (layout, density, personality, motion, interaction model).
  - If two variants differ only in accent colour or copy, they count as one direction and one must be replaced.
  - Every variant must fully work, with realistic content and no lorem ipsum.
  - Variants are shown one at a time at full size in realistic context, never as thumbnails, and switching between them is instant.
  - The agent screenshots each variant, stops and lets the user choose. Then `riff <variant>` for another round or `keep <variant>` to promote it.
  - Production code is never touched during exploration.
- **frontend-design** (local plugin). Process: plan tokens (4 to 6 named hex values, typefaces and roles, layout with ASCII wireframes, principles) -> review the plan against the brief and revise anything generic -> build -> critique with screenshots -> remove one accessory.
- **ask-emil** chain: prototype -> build (animate/choreograph/gestures) -> break-ui + review-animations + mobile-native + fix-layout-shift -> learn-taste.

Suggested pipeline for designer agents, combining these:
1. Concept metaphor
2. 3 named directions on different axes (prototype)
3. Token plan, then a genericness self-review (frontend-design)
4. Build
5. Render at the real size: 480x480 round mask for the LVGL screen, phone and desktop for the web
6. Critique against the checklist below, plus break-ui and review-animations
7. Refine
8. learn-taste to record the owner's corrections in DESIGN.md

### 3. Rules to hand to designer agents

**Direction and concept**
- Start from a concept rooted in the subject (espresso: crema, puck, portafilter, extraction curve, latte paper), not from "clean/minimal/premium".
- Explore at least 3 named directions on different axes before committing. Same layout with a different accent colour counts as the same direction.
- Spend boldness in one place. On the round screen that is the big centred numeral plus the side arcs. Everything else stays quiet. Before shipping, remove one accessory.
- The brief overrides the defaults. A latte background, rust/caramel accent and Meraki-like serif numerals are requested, so use them. Pick specific hex values deliberately, not the generic AI defaults (#F4F1EA cream, #D97757 terracotta).
- Visual structure must carry information. Labels, dividers and numbering appear only if they mean something. This fits the owner's request for side arcs with no text labels.
- Simplicity, not minimalism: the most important value must be the most obvious, and the common path comes first with advanced options one level deeper.
- Familiarity and mapping: put a control next to what it affects. If a control needs a label to explain it, the mapping is weak.

**Typography**
- Choose typefaces on purpose: one or two families, and if two, clearly distinct. Follow an explicit type scale.
- Tracking depends on size: large numerals get negative tracking (about -0.02em), small text slightly positive. Leading is tight on display text and looser on body.
- Changing numbers use `font-variant-numeric: tabular-nums`, so temperature, pressure, weight and timer values do not jitter. On LVGL, use a monospaced-digit font or fixed-width label boxes (this LVGL equivalent is my inference).
- Avoid: one accented word in a headline, ALL-CAPS labels, unnecessary labels above content, middle-dot meta strings, an arrow appended to buttons, monospace for small data labels.
- Body text is capped near 65ch. Use sentence case and active verbs, and keep the same name for an action throughout ("Brew" produces a "Brewing" state).

**Surfaces and colour**
- Prefer semi-transparent shadows over solid borders.
- Use concentric radii (outer radius = inner radius + padding). Do not put the same radius on everything regardless of hierarchy.
- Translucent "petal" surfaces: never stack a light translucent layer on another, because legibility collapses. Bigger surfaces read as thicker, with more blur and a deeper shadow.
- Put colour on a solid layer, not on the translucent foreground.
- Respect `prefers-reduced-transparency` and `prefers-contrast`.
- No decorative gradient washes.
- At the edges of scrolling content, use a fade or mask instead of a 1px divider.

**Motion (web; the principles also apply to LVGL anims)**
- First decide whether something should animate at all, by how often the user sees it:
  - 100+ times a day, or triggered by keyboard: never animate.
  - Tens of times a day: reduce.
  - Occasional (modal, sheet, toast): standard.
  - Rare (onboarding, shot complete): delight is allowed.
- Every animation needs a purpose: spatial consistency, state, explanation, feedback, or preventing a jarring change.
- Easing: enter and exit use ease-out, on-screen movement uses ease-in-out, hover and colour use ease, constant motion (progress) uses linear. Never ease-in on UI.
- Use strong custom curves:
  - `--ease-out: cubic-bezier(0.23, 1, 0.32, 1)`
  - `--ease-in-out: cubic-bezier(0.77, 0, 0.175, 1)`
  - `--ease-drawer: cubic-bezier(0.32, 0.72, 0, 1)`
- Durations:
  - Press feedback: 100 to 160ms.
  - Tooltip: 125 to 200ms.
  - Dropdown: 150 to 250ms.
  - Modal or drawer: 200 to 500ms.
  - All other UI stays under 300ms.
  - Exit is faster than enter.
- Every pressable element gets `scale(0.97)` on `:active`, with transition `transform 160ms var(--ease-out)`.
- Give feedback on pointer-down, not on release.
- Never enter from `scale(0)`. Use scale 0.95 + opacity 0.
- Popovers scale from their trigger. Modals stay centred.
- Enter and exit along the same path.
- Animate only transform and opacity; clip-path and measured height are the exceptions. Never `transition: all`. Never animate width, height, margin or top.
- Use CSS transitions, not keyframes, for anything retriggered (toggles, toasts). Use springs for gestures and interruptible motion, e.g. `{type:"spring", duration:0.5, bounce:0.2}`, with bounce kept to 0.1 to 0.3.
- Live sensor values must not be decoratively animated. If live data were a "functional graph", no animation is better. Arcs and gauges should track the value directly or with light smoothing (smoothing level is my inference).
- Staggers: 30 to 80ms, with non-uniform delays. Only one entrance per container. Never stagger high-frequency UI, and never block interaction while a stagger plays.
- Hover motion goes behind `@media (hover: hover) and (pointer: fine)`.
- `prefers-reduced-motion` means gentler motion (opacity crossfades), not zero motion.
- Keep blur under 20px. Use `filter: blur(2px)` to hide an imperfect crossfade.
- Haptics or sound must fire on the same frame as the visual, only at meaningful moments (shot start, target weight reached, error).

**Mobile web (the web UI is used on phones)**
- Apply the mobile-native fixes: no sticky hover, use `dvh` instead of `100vh`, input font size of at least 16px so the page does not zoom, safe-area insets, no tap-highlight flash, no `user-select` on buttons.
- Test on real hardware.

**Robustness**
- Run break-ui on every screen with worst-case data:
  - Long profile names and non-Latin text or emoji.
  - 0 and huge counts.
  - Missing sensor values (scale disconnected, NaN temperature).
  - Extreme numbers (temperature 0 or 160, pressure 0 or 15, weight negative or 9999).
- Run fix-layout-shift so nothing jumps when data or fonts arrive (the skill is not installed; it is in the upstream repo).

### 4. Critique checklist for spotting AI-slop UI

Fail the design if any of these hold without an explicit reason from the brief.

**Generic look (frontend-design plugin plus the pasted article)**
1. Content is chopped into identical rounded cards, with one radius everywhere and the same `rgba(0,0,0,.1)` shadow under each.
2. Soft gradient washes are used as decoration.
3. A stock dashboard layout ("big number + small label + supporting stats + gradient accent") is used by default rather than chosen.
4. Template chrome:
   - Tracked ALL-CAPS eyebrow labels above every heading.
   - "A · B · C" meta strings.
   - "WORD — fragment" labels.
   - "→" appended to buttons.
   - Monospace for small data labels.
   - #0B0B0B or #111 used in place of black.
5. Default palettes: cream #F4F1EA + serif + terracotta #D97757, or near-black + acid green. This brief asks for latte and rust, so the risk is only in landing on those exact default values without a reason.
6. Broadsheet hairline rules and zero radius used without a concept behind them.
7. Numbered markers (01/02/03) on content that is not a sequence.
8. One word in a headline accented by italic, bold or colour.
9. Unnecessary labels. The owner explicitly wants arcs without text.
10. Fade-and-slide-up on every section and hover transitions on every card, instead of one orchestrated moment.
11. Weak hierarchy: several elements compete, and the most important value is not the most obvious.
12. Inconsistent spacing: values that are not on a scale and that the designer cannot defend.
13. Repeated components that could belong to any product. Test: would a similar prompt produce the same result? If yes, revise.
14. Lorem ipsum, dead buttons, or "imagine this part".

**Craft defects (emil-design-eng, animate "Never Ship", review-animations)**
15. `transition: all`, `scale(0)` entrances, ease-in, or built-in weak easings on deliberate motion.
16. UI motion over 300ms (other than modal, drawer, sheet or toast), animation on frequent or keyboard actions, or uniform staggers.
17. No `:active` press feedback, or feedback fired on release.
18. Popover scaling from its centre, or enter and exit along different paths.
19. Width, height or margin animated, or keyframes on rapidly retriggered elements.
20. Ungated hover, or missing reduced-motion, reduced-transparency or contrast variants.
21. Numbers without tabular figures that jitter, or text that changes width and shifts the layout.
22. Solid borders where a semi-transparent shadow fits, non-concentric nested radii, or optical misalignment of icons and play glyphs.
23. A light translucent layer stacked on another, or flat grey text over a blurred surface.
24. Breaks under worst-case data (break-ui catalog), or a layout shift on load or after interaction.
25. No visible keyboard focus, poor contrast, or a layout broken on mobile.

**Process checks**
- Render at the real target size: a 480x480 round mask with the actual LVGL fonts for the display, and phone plus desktop widths for the web. Screenshot and critique from the images, not from code.
- Review again with fresh eyes, and step motion frame by frame or slow it 2 to 5 times.
- Report review findings as a `| Before | After | Why |` table (the emil-design-eng review format).

Unverified:
- The author and location of the skill in the pasted article (concept -> directions -> render -> critique).
- Whether newer upstream versions of the installed skills change any rule above. I read the upstream HEAD text, not the older local copies, so the rules here are upstream's.