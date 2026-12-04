<p align="center"><img src="docs/assets/anitamate-logo.svg" alt="AnitaMate logo" width="160px" /></p>

# AnitaMate

Smart controls for the **Lelit Anita PL042TEMD** espresso machine: a round touch screen, pressure and temperature profiling, a web UI and over-the-air updates.

AnitaMate is a community fork of [GaggiMate](https://github.com/jniebuhr/gaggimate) by [@jniebuhr](https://github.com/jniebuhr) and contributors. It runs on the standard GaggiMate hardware (LilyGo T-RGB display and GaggiMate Pro controller board) and keeps its firmware close to upstream, so fixes from new GaggiMate releases can be brought in.

<img src="docs/assets/standby-screen.png" alt="Standby screen" width="300px" />
<img src="docs/assets/brew-screen.png" alt="Brew screen" width="300px" />

## What is different from GaggiMate

- Updates come from this repository's releases (Stable and Nightly channels), not from upstream.
- Branding: the device shows up as AnitaMate (Wi-Fi hotspot, `anitamate.local`, MQTT, HomeKit).
- Planned: a custom touch and web UI, and a machine configuration for the Lelit Anita.

The hardware names (GaggiMate Pro, Standard, Max) refer to the GaggiMate boards and are unchanged.

## Firmware

| Part | Source | Runs on |
| --- | --- | --- |
| Display | `src/display/` | LilyGo T-RGB 2.1" round screen (ESP32-S3) |
| Controller | `src/controller/` | GaggiMate Pro board inside the machine (ESP32) |
| Web UI | `web/` | Served by the display at `http://anitamate.local/` |

The display and the controller talk over Bluetooth and must run the same version.

### Build

```shell
pio run -e display      # display firmware
pio run -e controller   # controller firmware
scripts/build_webui.sh  # web UI bundle, embedded into the display build
```

The desktop simulator (`pio run -e display-sim -t run`) is described in [sim/README.md](sim/README.md).

### Flash over USB

Connect the screen or the controller board with USB-C (never while the machine is on mains power), then:

```shell
pio run -e display -t upload
pio run -e controller -t upload
```

After the first install, both parts update from the web UI: **Settings > System & Updates**.

## Releases

- **Stable**: a `v*` tag builds and publishes a release. Version numbers follow the GaggiMate release the code is based on.
- **Nightly**: every push to `master` updates the `nightly` pre-release.

## Staying in sync with GaggiMate

[`UPSTREAM`](UPSTREAM) records the GaggiMate release this tree is based on. The **Upstream watch** workflow checks GaggiMate every day. When a new release appears, it only opens an issue (label `upstream`) with the release notes and the files that changed. It never changes code. The sync is done by hand, on a branch:

```shell
scripts/upstream-sync.sh            # latest GaggiMate release
scripts/upstream-sync.sh v1.11.0    # a specific release
```

## Documentation

Hardware installation, wiring and usage are covered by the GaggiMate documentation at [docs.gaggimate.eu](https://docs.gaggimate.eu/). The Lelit Anna guide is the closest to the Anita: [Lelit Anna PL41EM](https://docs.gaggimate.eu/docs/community-lelit-anna-pl41em/). Always check the wiring against your own machine before connecting mains power.

## Credits and license

AnitaMate is based on [GaggiMate](https://github.com/jniebuhr/gaggimate) © Jochen Niebuhr and the GaggiMate contributors. See [NOTICE](NOTICE) for details.

This work is licensed under [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/), the same license as GaggiMate. You may share and adapt it for non-commercial purposes, with attribution, under the same license.
