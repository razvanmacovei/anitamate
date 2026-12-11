# AnitaMate web app

The web app served by the display at `http://anitamate.local/`. Preact, Vite, Tailwind 4 and Lingui.

It is deliberately minimal: the machine itself (display and buttons) is where you brew, so the web
app only manages what is awkward on the display.

| Route                            | Page                                                                                                                           |
| -------------------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| `/`                              | Redirects to `/profiles`                                                                                                       |
| `/profiles`                      | Profile list: select, favourites, reorder, duplicate, import and export                                                        |
| `/profiles/:id`, `/profiles/new` | Profile editor (view, edit, create)                                                                                            |
| `/settings/:tab?`                | Settings: general, machine, calibration, bluetooth, plugins, system (updates, OTA)                                             |
| `/setup`                         | First-run setup wizard; also shown on any path while the machine reports `setupDone: false` (the display's setup QR opens `/`) |

Old links (`/ota`, `/scales`, `/pidtune`, `/dashboard-settings`) redirect to their settings tab;
removed pages (the live machine view, shot history, analyzer, statistics) and unknown paths land on
Profiles. Shot history is still recorded on the device and stays available through the REST API.

The ESP32 has little RAM and every concurrent HTTP connection costs some, so the build is one
`index.html`, one JS and one CSS file (no code splitting, all locale catalogs and the two fonts
inlined), plus the manifest and icons from `public/`. Keep it that way: no lazy routes. The native
app's own screens (`src/app/appUi.js`) load only behind `isApp`, so they never reach this bundle.

Use Node 22 (`nvm use` reads `../.nvmrc`), then `npm ci`.

| Command                | What it does                                                                      |
| ---------------------- | --------------------------------------------------------------------------------- |
| `npm run dev`          | Dev server at http://localhost:5173, proxies `/api` and `/ws` to `localhost:8080` |
| `npm run build`        | Production build into `dist/`                                                     |
| `npm run lint:check`   | ESLint                                                                            |
| `node --test test/`    | Unit tests                                                                        |
| `npm run format`       | Prettier                                                                          |
| `npm run i18n:extract` | Collect new strings into `src/locales/`                                           |

To work without a machine, start the mock backend first: see [scripts/dev-mock/README.md](scripts/dev-mock/README.md).

The firmware embeds this app through `scripts/build_webui.sh` at the repository root. The `/ws` messages and REST endpoints are a public contract (Home Assistant and other clients use them): add fields, do not rename or remove them.
