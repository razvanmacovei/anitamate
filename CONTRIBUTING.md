# Contributing to AnitaMate

Thanks for helping. Bug reports, ideas, translations and pull requests are all welcome.

## Before you start

- **Bugs and ideas**: open an issue with the [bug](https://github.com/razvanmacovei/anitamate/issues/new?template=bug_report.yml) or [feature](https://github.com/razvanmacovei/anitamate/issues/new?template=feature_request.yml) form. For larger changes, open an issue first so we can agree on the direction before you write code.
- **Where a change belongs**: changes specific to AnitaMate (the screen and web design, branding, Lelit Anita support) belong here. Fixes to the shared firmware, the controller or the Bluetooth protocol are better sent to [GaggiMate](https://github.com/jniebuhr/gaggimate) first (it requires their CLA); AnitaMate picks them up through the upstream sync described in the README.
- **Safety**: the firmware drives a heater and a pump on mains voltage. Never weaken the controller's safety checks (thermal runaway, timeouts), and never test changes on a machine that is open and plugged in.

## Repository layout

```
.
├── boards/             # PlatformIO board definitions
├── data/               # Files for the display's filesystem (default profiles)
├── docs/
│   ├── assets/         # Logo and README screenshots
│   └── design/         # Design brief, research, screen spec (v2/spec.md) and the simulator
├── lib/                # GaggiMateController, NanoPbComm (BLE protocol), BLE scales, OTA, PID
├── scripts/            # Build, release, formatting and upstream-sync helpers
├── sim/                # Desktop simulator of the display (SDL)
├── src/
│   ├── controller/     # Firmware for the controller board
│   └── display/
│       ├── core/       # Controller, settings, processes, profiles
│       ├── plugins/    # Scales, MQTT, HomeKit, shot history, ...
│       └── ui/anita/   # The AnitaMate touch UI (hand-written LVGL)
├── test/               # Native unit tests (pio test -e native)
├── web/                # Web app (Preact, Vite, Tailwind, Lingui)
└── platformio.ini
```

The main PlatformIO environments:

| Environment | What it builds |
| --- | --- |
| `display` | Display firmware for the LilyGo T-RGB |
| `controller` | Controller firmware for the GaggiMate Pro board |
| `display-sim` | The display firmware as a desktop app, with a fake controller |
| `native` | Unit tests that run on your computer |
| `display-legacy-ui` | The original GaggiMate UI, for comparison |

### Display UI

The touch UI lives in `src/display/ui/anita/`. `ViewModel` turns the controller state into what the screen shows, `screens/` has one file per screen, `widgets/` the shared parts (edge arcs, the Bloom, the disc). The design rules are in [`docs/design/v2/spec.md`](docs/design/v2/spec.md); please follow them: one idea per screen, centred, no borders, the copper palette from `theme.h`.

### Web app

`web/` is a Preact app. The `/ws` messages and the REST API are used by the Home Assistant integration and by other clients, so do not rename or remove fields; add new ones instead. The API is described in [`docs/websocket-api.yaml`](docs/websocket-api.yaml).

## Set up

1. Fork the repository and create a branch from `main` (`feature/...`, `bug/...`, `chore/...`).
2. Install [PlatformIO](https://platformio.org/install/cli) and Node 22 (`nvm use` reads `.nvmrc`).
3. Build once to check your setup:

   ```shell
   scripts/build_webui.sh
   pio run -e display -e controller
   ```

## Develop without a machine

- **Screen**: `pio run -e display-sim -t run` opens the real display firmware in a window. `--screen <name> --screenshot out.bmp` renders a single screen, which is handy for pull request screenshots. See [sim/README.md](sim/README.md).
- **Web app**: run it against the mock backend described in [`web/scripts/dev-mock/README.md`](web/scripts/dev-mock/README.md). Never point a dev server at a real machine.

## Checks

Run these before you open a pull request:

```shell
pio test -e native                         # firmware unit tests
pio run -e display -e controller           # both firmwares build
cd web && npm run lint:check && node --test test/ && npm run build
```

Formatting: `scripts/format.sh` for C/C++ (clang-format), `npm run format` in `web/` for the web app (Prettier).

New user-facing text in the web app goes through Lingui (`` t`...` `` or `<Trans>`); run `npm run i18n:extract` in `web/` after adding strings. English is enough, translations can follow in separate pull requests.

## Pull requests

- Keep each pull request focused on one change and explain why it is needed.
- Add screenshots (simulator or web) when the UI changes, before and after.
- Say how you tested it: simulator, mock backend, or a real machine (which one).
- Commit messages are short one-line sentences, for example `Show the profile chevrons while heating`.
- CI must pass. A maintainer reviews and merges into `main`; every merge goes out in the next nightly build.

## Code of conduct

Be kind and assume good intent. Critique the code, not the person.
