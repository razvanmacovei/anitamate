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
