# Owner notes to apply after the v3 workflow

- 2026-12-05 14:40 (corrected 14:41: it is the "g" of grams, not "C"): "g de la grame intra sub linie si buton de stop ii prea alb". The "g" unit after the weight (e.g. "31.0 g" in the brewing pair) runs under a line (likely the right side arc): every unit must sit clear of any line, on every screen. The Stop button is too white: make it quieter (translucent cream circle with a thin stop square, no bright filled pill).

Applied after the v3 workflow (rev 5):
- Units with a descender ("g") are lifted by it, so no unit drops below the numerals' baseline (fnum and the shot pair). Pair units are 20 px; default unit size is 28% of the numeral.
- Every Stop (shot, flush, steam, water, grind) is a glass disc (cream 14%) with a thin 1.8 px outlined square. Solid cream is kept for Start and the other "next step" actions.

- 2026-12-05, round 6 (second message, verbatim): "in standby trebuie sa arate ceasul, dupa daca ii dai un touch, de deschide ecranul mai mare si apare butonul de oprneste aparat, apare Meniu, aparatul intepe sa se incalzeaza default in brew mode, user selecteaza brew si face cafea, din meniu prinpial sa poata sa inchida aparul si dupa el incepe sa se raceasa si sa se opreasca". With it: the play triangle in Start is off-centre; why does Undo exist; add the small status icons GaggiMate had (Wi-Fi, Bluetooth); the menu circles switch the machine's mode; Steam must show the real boiler and say when it is ready; after a coffee, Start only once the boiler is back at temperature ("trebuie să le lase doar după ce ajunge iar la temperatura necesară").

Applied in round 6 (spec v3.9):
- Power flow: Standby asleep = the clock only; a touch wakes it (the clock grows to 120, the status row and a glass ⏻ appear, 8 s back to sleep); ⏻ turns the machine on into the menu, heating in Brew mode; Brew opens the coffee screen; ⏻ in the menu (replaces the moon) turns it off: "Turning off", the boiler cools and the bloom closes, below 50° the clock. The mains switch boots to Standby awake.
- Menu = mode switch (Brew 93, Steam 135, Water 90); the current mode's circle is marked and its ring shows the heating progress; the top line says "58° ↑ 93°" or "• Ready".
- Steam: hero = live boiler, "↑ 135°" while heating, "• Ready" at temperature, − + change the target, ✓ back to Brew mode.
- After a shot the boiler drops about 6° and climbs back; Done and the coffee screen show the glass disc until the ready moment; the heating tap only hints "Ready at 93°" (queued shot removed).
- Status row at y 42: Wi-Fi and scale always with their state (connected, struck, searching pulse, setup), update only when waiting.
- Undo removed from the device (Adjust ✓ saves, "Saved").
- Play glyph re-centred: it sat 5 px right of the disc centre (path box plus a +2 px offset in code); now box +1 px, ink centroid -1 px.

Review fixes after round 6 (spec v3.9 item 9):
- On the woken clock and while turning off, the status icons act in place only (Wi-Fi reconnects, the scale searches); they never open Info or the menu, so the machine only turns on with ⏻. Info goes back to where it was opened (the clock if the machine is off).
- The power-on ⏻ on the woken clock is a solid disc: it is the one next step. While turning off it stays glass.
- Steam at temperature: the solid ✓ that switched back to Brew is gone (one tap cooled the boiler before steaming). No disc at "• Ready"; leave through the menu. The big number snaps to the target at the ready moment, as on Brew. The "Ready at 135°" hint now shows (Steam and Water have a top line).
- The brew switch follows rule 6: no shot below the brew band or outside Brew mode; the top line says "Ready at 93°" or "Brew mode first". "Cold" remains only for a remote start (open decision 8).
- Done while the boiler recovers: "87° ↑ 93°" above the verdict, and the glass core empties to the dip and refills, so the wait reads at a glance.
- The menu says "• Steam ready" / "• Water ready" away from Brew. Hot water ▶ waits until the boiler is at least at the water temperature.
- Stale v3 spec lines fixed (queued shot, "15 min: Standby", Done "▶ after 1.5 s", solid ■ for Stop, undo timers). Romanian: "o atingere face tara".

- 2026-12-06, round 7 (verbatim): "Mai sint cateva detalii mici de fixat dar in rest mergem pe directia buna. In primil rand dacs se poate ca ceasul cand ii aparul inchis sa foe ca un fel de all is on dosplay cun ii la iphone, nu trevuie multe fps, stii ce zic? Daca nu se poate ii ok cum ii acum. Dupa la touch buton de trebuie sa fie din aia dd turn on, acum ii start ca la brew ai ii prea alb, dupa temperatura cim se incarca apare pe cercul de la brew, trebuie sa fie marginea stanga mereu. Indicatorul de temperatura de pd margina mereu tevuie sa fie acolo, trebuie sa arata si nivelul setat la care trevuie sa ajunga si valoarea reala. Indicatorul gen are o linie unde trebuie sa ajunga la 93 la brew sau 123 la steam sau cat ii setat, stii ce zic ?"

Applied in round 7 (spec v3.10):
- Always-on clock: with the machine off the clock never times out. Ground under 82% black, clock Fraunces 92 cream 42%, the date under it (Nunito 18 latte 30%), nothing else (no arc, no disc, no status row). Redrawn once a minute; the group shifts by at most 4 px every 3 minutes. Firmware: minimum backlight PWM, a 1-minute lv_timer, no bloom task (IPS LCD, no burn-in, the shift is optional).
- Power button on the woken clock: glass disc (cream 14%) with a cream ⏻ (30 px box), never the solid white disc on the standby screen. Same glass ⏻ while turning off.
- Menu: the heating ring around the current mode's circle is gone; the circle is only marked (ring cream 90%, fill 8%, cream word).
- Left edge arc on every screen while the machine is on (menu, brew, brewing, Done, Steam, Water, Flush, Grind, Adjust, Profiles, Info, cooling) and while turning off; absent on the clock. Value from the bottom to the live temperature (honey while travelling, cream at target) plus an 18 px hairline tick across the arc at the setpoint (93 Brew, the steam target, the water target, 50 while turning off). Scale fixed per mode: Brew and Water 20 to 140, Steam 20 to 170 (after review, was 160), eased on a mode change. No labels; no text within 13 px of the tick band on any state.
- Presets: home-cooling and steam-123 added; standby, standby-awake, home-heating, cooling, shutdown show the new look. Page: "Runda 7" block, one open decision left (a dim arc on the clock).

Review fixes after round 7 (spec v3.10 item 7):
- No circle shows the heating any more: the glass disc on the brew screen, Done, Steam and Water stays empty while the boiler heats or recovers (it used to fill from the centre) and turns into ▶ only at the target. The heating is read only on the left arc, against its tick. Same on the web.
- Arc scales are the same on the panel and the web: Brew, Water, Grind and turning off 20 to 140 (93 at 61%), Steam and the hot error 20 to 170 (135 at 77%; steam targets go up to 165).
- Done while the boiler recovers: the arc is honey below the tick (it was cream), matching the honey "89° ↑ 93°".
- The tick is drawn over the fill on both, so it stays readable when the fill passes it.
