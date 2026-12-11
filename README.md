<p align="center"><img src="docs/assets/anitamate-logo.svg" alt="AnitaMate logo" width="140px" /></p>

<h1 align="center">AnitaMate</h1>

<p align="center">
  Smart controls for the <b>Lelit Anita PL042TEMD</b>: a round touch screen, temperature and pressure profiling, a web app and Home Assistant.
</p>

<p align="center">
  <a href="https://github.com/razvanmacovei/anitamate/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/razvanmacovei/anitamate?color=b5532f"></a>
  <a href="https://github.com/razvanmacovei/anitamate/actions/workflows/build-nightly.yml"><img alt="Nightly build" src="https://img.shields.io/github/actions/workflow/status/razvanmacovei/anitamate/build-nightly.yml?branch=main&label=nightly"></a>
  <a href="https://creativecommons.org/licenses/by-nc-sa/4.0/"><img alt="License CC BY-NC-SA 4.0" src="https://img.shields.io/badge/license-CC%20BY--NC--SA%204.0-lightgrey"></a>
</p>

<p align="center">
  <img src="docs/assets/screen/ready.png" alt="Ready: the profile's pressure graph" width="30%" />
  <img src="docs/assets/screen/brewing.png" alt="A shot: the live pressure over the profile" width="30%" />
  <img src="docs/assets/screen/done.png" alt="Done: a verdict and what to change" width="30%" />
</p>

<p align="center"><b><a href="https://claude.ai/artifact/RWZX2hruGCocRFT6nzk2de">Try the interactive demo</a></b>: every screen, in the browser.</p>

AnitaMate is a community fork of [GaggiMate](https://github.com/jniebuhr/gaggimate) by [@jniebuhr](https://github.com/jniebuhr) and contributors. It runs on the standard GaggiMate hardware (LilyGo T-RGB round display and GaggiMate Pro controller board) and keeps the firmware close to upstream, so fixes from new GaggiMate releases can be brought in. What it adds is a calmer, single-purpose interface designed around one machine.

## The screen

One idea per screen, everything centred, no borders. A copper ground, cream type and a soft "Bloom" that grows with the shot.

| | | |
| :---: | :---: | :---: |
| <img src="docs/assets/screen/standby.png" width="220" /> | <img src="docs/assets/screen/home.png" width="220" /> | <img src="docs/assets/screen/ready.png" width="220" /> |
| Always-on clock while the machine is off | Menu: the live temperature on top, Brew, Steam, Water; flush and ⚙ below | Brew: the profile's pressure graph, its temperature and yield |
| <img src="docs/assets/screen/brewing.png" width="220" /> | <img src="docs/assets/screen/done.png" width="220" /> | <img src="docs/assets/screen/water.png" width="220" /> |
| A shot: the live pressure draws over the profile | Done: the verdict and what to change next time | Hot water: the millilitres poured, estimated from the pump |

- **Always-on display**: a dim clock while the machine is off, like a phone's always-on screen. A touch wakes it; after 8 s it dims again. It can be turned off in Settings.
- **Edge arcs**: temperature on the left (with a tick at the target, 93 ° for brew, 135 ° for steam) and weight on the right (with a tick at the target yield), always in the same place.
- **Safe second shot**: the start button stays disabled until the boiler is back at temperature.
- **Settings on the screen**: the ⚙ in the menu opens the screen's own settings, one per page: rotate the screen 180° (for a screen mounted upside down), brightness, the always-on clock, 12 or 24 h, when the machine turns itself off, and the web app's QR code. The rotation is also in the web app, under Settings > General.
- **Power**: touch the clock, tap ⏻ to start heating in Brew mode. To turn the machine off, hold the screen anywhere for 2 s: a line runs round the rim and closes.
- **Status icons only when needed**: Wi-Fi and the scale appear on top only when they are not connected.
- **Event log**: errors, warnings, disconnections, every shot and every restart are kept on the display (at `/api/log/ev0.txt`), so a problem can be looked at later.

The [interactive demo](https://claude.ai/artifact/RWZX2hruGCocRFT6nzk2de) is built from [`docs/design/v2/prototype/simulator.html`](docs/design/v2/prototype/simulator.html) (open it with `?full` for the list of every screen).

## The web app

The display serves a small web app at `http://anitamate.local/`, in the same design: coffee profiles (create, edit, import, favourites), all settings, and software updates. It is deliberately minimal, one script and one stylesheet, so the display's memory stays free for Wi-Fi. The live shot is on the machine's own screen; shots are still recorded on the display and readable through the API.

## Features

- Temperature PID with a ready preset for the Lelit Anita: pick "Lelit Anita PL042TEMD" in the setup wizard or in Settings > Machine.
- Pressure and flow profiling, pre-infusion, targets by weight or time.
- Bluetooth scales: Acaia, Bookoo, Decent, DiFluid, Eureka Precisa, Felicita, Timemore, Varia and more.
- Home Assistant through MQTT discovery, plus HomeKit.
- Over-the-air updates for the display and the controller, from this repository's Stable and Nightly releases.

## Hardware

| Part | Source | Runs on |
| --- | --- | --- |
| Display | `src/display/` (UI in `src/display/ui/anita/`) | LilyGo T-RGB 2.1" round screen, 480×480 (ESP32-S3) |
| Controller | `src/controller/`, `lib/GaggiMateController/` | GaggiMate Pro board inside the machine (ESP32) |
| Web app | `web/` | Served by the display |

The display and the controller talk over Bluetooth and must run the same version. Hardware installation and wiring follow the GaggiMate documentation at [docs.gaggimate.eu](https://docs.gaggimate.eu/). The closest guide to the Anita is the [Lelit Anna PL41EM](https://docs.gaggimate.eu/docs/community-lelit-anna-pl41em/). The machine works with mains voltage: always check the wiring against your own machine, and unplug it before opening it.

## Install and update

Connect the screen or the controller board with USB-C (never while the machine is on mains power), then:

```shell
scripts/build_webui.sh                # web app bundle, embedded into the display build
pio run -e display -t upload          # display
pio run -e controller -t upload       # controller
```

After the first install, both parts update from the web app: **Settings > System & Updates**.

- **Stable**: a `v*` tag builds and publishes a release. Version numbers follow the GaggiMate release the code is based on.
- **Nightly**: every push to `main` updates the `nightly` pre-release.

## Develop

```shell
pio run -e display-sim -t run         # the real display firmware in a desktop window, see sim/README.md
pio test -e native                    # firmware unit tests
cd web && npm ci && npm run dev       # web app at http://localhost:5173
```

The web app can run against a mock machine, without hardware: see [`web/scripts/dev-mock/README.md`](web/scripts/dev-mock/README.md). Design notes and the screen specification live in [`docs/design/`](docs/design/).

Contributions are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request, and use the issue forms for bugs and ideas.

## Staying in sync with GaggiMate

[`UPSTREAM`](UPSTREAM) records the GaggiMate release this tree is based on. The **Upstream watch** workflow checks GaggiMate every day. When a new release appears, it opens an issue (label `upstream`) with the release notes and the changed files. It never changes code. The sync is done by hand, on a branch:

```shell
scripts/upstream-sync.sh            # latest GaggiMate release
scripts/upstream-sync.sh v1.11.0    # a specific release
```

## Credits and license

AnitaMate is based on [GaggiMate](https://github.com/jniebuhr/gaggimate) © Jochen Niebuhr and the GaggiMate contributors. See [NOTICE](NOTICE) for details. AnitaMate is not affiliated with GaggiMate or Lelit.

Licensed under [CC BY-NC-SA 4.0](LICENSE), the same license as GaggiMate. You may share and adapt it for non-commercial purposes, with attribution, under the same license.
