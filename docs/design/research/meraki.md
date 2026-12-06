MERAKI ESPRESSO MACHINE DISPLAY UI: WEB RESEARCH REPORT (read-only; nothing modified in either repo)

Scratch copies of the evidence images are in /private/tmp/claude-501/s/319674302753/scratchpad/research/meraki/img/. The ones that matter:
- hmi_big.png: crop of the rust home screen, from Tom's Coffee Corner.
- Waage_Differenz-1200x900.png: the "18.3 g" dose screen, from china-gadgets.de.
- Milchaufschaeumen-1200x901.png: the milk-temperature picker.
- Einstellungen-1200x901.png: the settings or control-centre grid.
- hc1_screen_big.png: the Kickstarter render of the home screen.
- x_Meraki-Gen1-Vs-Gen-2.png: the sleeping-face idle screen on the white Gen 2.

Coverage limits:
- The official merakitech.com, Kickstarter, Indiegogo, manuals.plus, bellabarista and buydirectny all returned 403, 429 or a Cloudflare challenge. Nothing below comes from Meraki's own pages.
- Facts come from third-party review text and from my own look at review photos. I sampled pixels from JPEG photos of a screen, so every hex value is approximate. White balance in the photos shifts the hues.
- I found NO public image or text showing the brewing screen with rotating translucent petals and "Espresso 32 s | 36 g". No source I could reach describes the steam screen as a live screen or describes petal animations. Those details are UNVERIFIED and come only from the owner's own screenshots (Images #2 to #4 in the task). Treat his screenshots as the reference for that state.

1. Hardware and interaction model
- The screen is a round touchscreen in a black bezel, on a tilting neck above the group head. Sources: "Die Bedienung erfolgt dabei über ein rundes Touchscreen, welches in der Neigung leicht angepasst werden kann" (https://www.china-gadgets.de/meraki-espressomaschine-test/). "a circular touch display", "the rounded HMI" (https://tomscoffeecorner.com/meraki-espresso-machine-review/). "a circular display on the top that guides you through the espresso-making process" (https://www.yankodesign.com/2024/08/20/the-meraki-espresso-machine-is-what-you-get-if-apple-and-dyson-collaborated-to-design-a-coffee-maker/).
- Input is touch only. No rotary bezel or knob on the display is mentioned anywhere, and none is visible in the photos. The bezel is a plain thick black ring.
- Physical controls are separate: a power key on top of the display, which a reviewer struggled to find (china-gadgets.de). There are paddle switches on the brew and steam towers that "allow the user to use the brewing and steaming independent of the screen". The grinder can only be started from the screen (tomscoffeecorner.com; https://dipacci.com.au/blogs/news/meraki-espresso-machine-review-is-this-all-in-one-dual-boiler-worth-it).
- Screen size and resolution: not found in any source. UNVERIFIED.
- The menu is built around three functions, Mahlen, Brühen and Schäumen (grind, brew, froth), plus a "Kontrollzentrum" holding Wi-Fi, display brightness, cleaning modes and tips (china-gadgets.de).
- Values the UI sets: dose, yield, brew temperature, pre-infusion, and milk programs that stop at a target temperature (https://kaffeemacher.ch/en/blogs/kaffeewissen/meraki-test). There is no live pressure readout and no flow control (tomscoffeecorner.com).
- A live shot timer is shown during extraction, with a dose example of 18.0 g and a yield of 36.0 g (https://www.baristamagazine.com/test-drive-meraki-tech-x-timemore-home-espresso-machine/).
- Only one flow shows at a time. Steaming during a shot hides the shot timer, and the user has to "press back through the menus" (https://coffeeblog.co.uk/?p=31153; Tom's Guide says the same).
- The manual says the homepage background can be customized (manuals.plus summary seen in search results; the page itself returned 403, so UNVERIFIED in detail).

2. Screen states with sources
a) Idle or sleep
- Gen 2 (white machine): a black screen with a minimal "sleeping face", two closed-eye curves (https://coffeeblog.co.uk/wp-content/uploads/2026/04/Meraki-Gen1-Vs-Gen-2.jpg).
- Marketing renders: a full-bleed photo wallpaper (white blossoms) with "Meraki 1", a date, and small text blocks in corner-ish positions (https://cdn.homecrux.com/wp-content/uploads/2024/08/Meraki-Espresso-Machine-3-1.jpg; Yanko image _02).

b) Home, "recipe select" with three circular options
- Three large outlined circles in a triangle: Grinder at top, Brew lower-left, Steam lower-right.
- Each ring is a thin white stroke of about 2 px. The ring is broken by a gap where its label sits, and the label is set along the arc, hugging the circle's outside. "Grinder" sits at the top of the top ring, "Brew" runs up the left side, and "Steam" runs up the right side.
- A line icon sits in each circle (beans, cup on saucer, steam cloud). A clock ("07:15") is centred at the bottom, and a small "v" chevron is at the top edge (pull-down).
- Source photo: https://tomscoffeecorner.com/wp-content/uploads/2025/04/Meraki-HMI.jpeg. The Kickstarter render shows the same layout on darker rust: https://cdn.homecrux.com/wp-content/uploads/2024/08/Meraki-Espresso-Machine-1.jpg.
- Gen 2 photos show the same three-circle home on a dark or black background (https://www.china-gadgets.de/app/uploads/2026/09/Meraki_Espressomaschine_Design_Aufmacher-1200x675.jpg; coffeeblog Gen 2 images).

c) Grind / dose setting
- The centre is a big horizontal pill, filled in a pale colour, spanning about 70% of the width. Inside it is a large light-weight numeral "18.3", with a small "g" set low on the right of the pill and a small "+" at the pill's left.
- Above it is a small outlined circle with "14", which is likely the grind setting (UNVERIFIED meaning). Below it is an outlined circle with "OK".
- A tiny "<" chevron sits on the far left edge for paging back, and there is a small dot near the bottom.
- The background has a fine dotted or halftone texture.
- Source: https://www.china-gadgets.de/app/uploads/2026/09/Meraki_Espressomaschine_Waage_Differenz-1200x900.jpg

d) Milk temperature picker
- Title "Milchtemperatur" at the top in small white semibold sans.
- A vertical scroll-wheel list of numbers: the centre value "55" is large and bold, ±1 values are medium, and ±2 values are smaller and faded. A "°C" unit sits to the right of the centre value.
- An outlined circle "OK" is at the bottom.
- A small yellow dot sits on the LEFT edge at mid-height. It is the closest thing to a side indicator in any photo; its meaning is UNVERIFIED.
- Source: https://www.china-gadgets.de/app/uploads/2026/09/Meraki_Espressomaschine_Milchaufschaeumen-1200x901.jpg

e) Control centre / settings
- Seven filled pale circles with line icons: one in the centre (gear) and six around it (cleaning brush, light bulb, alarm clock or schedule, water drop with heat, scale with clock, beans with refresh).
- No text labels. A small "^" chevron is at the bottom (swipe up or close).
- Source: https://www.china-gadgets.de/app/uploads/2026/09/Meraki_Espressomaschine_Einstellungen-1200x901.jpg

f) Brewing with petals ("Espresso 32 s | 36 g"), steam/milk-in-progress, and the bottom stop button
- No public source found. UNVERIFIED; rely on the owner's screenshots.
- CoffeeSense: NFC bag scan then "dose and brew recommendations were displayed" (kaffeemacher.ch).

3. Palette
All values are approximate, sampled from photos (sRGB):
- Rust / burnt orange, Kickstarter render home: deep edge about #7F3501, mid about #A66731 to #BD7748, giving a radial vignette (dark edges, lighter centre).
- Caramel / apricot, Tom's Coffee Corner photo, brighter: about #EAA257 to #EDB485 lower, #F4C3A8 to #F4D0C1 upper. That is a soft vertical or radial gradient, apricot to peach-cream.
- Gen 2 caramel / khaki (photos with warmer white balance): about #8B7954 to #A3895C to #BD9F6C. Settings screen background about #A27D4A.
- Cream / peach outline colour in the render: about #E4B594.
- Pale fills (dose pill, settings circles) measure #88C2DD to #C5F8FF, which is icy pale blue. This is likely partly camera white balance or panel tint, so it is UNVERIFIED whether the real UI colour is cream or ice-blue. The owner's screenshots show it as cream. Text and outlines on top of these fills use a light blue-grey line colour.
- Text: white (#FFFFFF) on caramel. The fill-pill text is a mid blue-grey.
- Accent dot: warm yellow, about #E5C36A.
- Bezel and body: matte black (about #1C1F21 measured on the bezel). A matte white variant exists (Gen 2); both colourways are confirmed by Yanko Design and coffeeblog.
- Brand accent in marketing: copper / orange, e.g. the copper "Meraki" pump badge (Yanko image _12).

4. Typography
- All observed UI type is SANS-SERIF; I saw no serif numerals.
  - Labels and clock: small, bold, geometric/rounded sans with wide letterforms (Grinder / Brew / Steam / 07:15).
  - Dose numeral "18.3": large, LIGHT or thin weight. It fills about 40% of the pill height, roughly 25 to 30% of screen diameter tall.
  - Picker centre "55": bold and large, with neighbours stepping down in size and opacity.
- Units are set much smaller than the number and offset. "g" is about 30 to 35% of the numeral height, baseline-aligned, and placed at the far right of the pill, not tight against the number. "°C" is about half the numeral height, placed to the right with a wide gap.
- The "32 s | 36 g" pattern (small units after numbers, separated by a thin vertical bar) is from the owner's screenshot only. UNVERIFIED publicly.
- Marketing type is a wide geometric sans, e.g. "Independent Steam Boiler" (Yanko image _13).

5. Layout grid on the round screen (observed)
- Top band: screen title or small status ("Milchtemperatur"), a secondary value in a small ring ("14"), or a pull-down "v" chevron.
- Centre: one hero value (pill, picker, or a three-circle cluster).
- Bottom band: a circular action button ("OK") or the clock. A small "^" chevron marks a swipe-up sheet.
- Edges: a "<" chevron hugging the left edge for back or paging, and a small coloured dot on the left edge.
- Everything is centred and symmetric. Content keeps a clear safe margin (about 8 to 10%) from the circular edge, and labels follow the circle's curvature.
- Side arc lines for temperature or pressure: NOT visible in any public photo I found (only the left-edge dot). UNVERIFIED. This is the owner's preferred element from his screenshots, so it can be designed freely.

6. Animations
- No source describes animations: no petal rotation, progress rings or transitions. All UNVERIFIED. The countdown or timer during extraction is confirmed (baristamagazine; T3 headline summary).

7. Distinctive elements we must NOT copy (brand-identifying)
- The "Meraki" wordmark, and the dot-and-dash mark ("•••  ▬  •") printed on the machine and pump badge.
- The CoffeeSense concentric-rings-with-bean logo (photo: Meraki_Espressomaschine_Coffeesense_NFC).
- The exact three-ring home composition: Grinder / Brew / Steam in a triangle, ring stroke broken by an arc-set label, clock beneath. This is their signature screen. Use a different arrangement and do not set labels on ring gaps.
- The exact rust-to-apricot vignette background and the halftone or dot-grain texture. Our base is light white/latte anyway.
- Their icon set (beans, cup-on-saucer, steam-cloud-with-arrow, and the settings glyphs), the sleeping-face idle screen, and the petal artwork from the owner's screenshots. Draw our own motif.
- Product names "CoffeeSense", "Espresso OS", "Meraki 1".

8. Safe to borrow as general language
- One hero number per screen, with small offset units.
- Outlined circular OK or stop buttons at the bottom.
- Edge chevrons for paging, and a scroll-wheel picker with size and opacity falloff.
- A warm caramel / cream / black palette family.
- Content that follows the circle's curvature, and minimal labels.
- Thin side-arc indicators (not used by Meraki in any public evidence, so these are ours to define).

Sources: https://www.china-gadgets.de/meraki-espressomaschine-test/ ; https://tomscoffeecorner.com/meraki-espresso-machine-review/ ; https://www.yankodesign.com/2024/08/20/the-meraki-espresso-machine-is-what-you-get-if-apple-and-dyson-collaborated-to-design-a-coffee-maker/ ; https://www.homecrux.com/meraki-espresso-machine/268490/ ; https://coffeeblog.co.uk/?p=31153 ; https://kaffeemacher.ch/en/blogs/kaffeewissen/meraki-test ; https://www.baristamagazine.com/test-drive-meraki-tech-x-timemore-home-espresso-machine/ ; https://dipacci.com.au/blogs/news/meraki-espresso-machine-review-is-this-all-in-one-dual-boiler-worth-it ; https://www.t3.com/home-living/coffee-machines/this-usd2-000-coffee-machine-just-went-to-the-top-of-my-wishlist-because-of-this-feature ; https://www.tomsguide.com/home/coffee-makers/meraki-espresso-machine-review ; https://dailycoffeenews.com/2024/08/20/meraki-espresso-machine-finds-a-quick-1-million-on-kickstarter