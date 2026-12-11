# Dev mock and screenshots

Dev only, never bundled. Lets the web run and be photographed without a machine.

```sh
node scripts/dev-mock/mock-backend.mjs &        # :8080, the port vite.config.js proxies /api and /ws to
npx vite --port 5173 --strictPort &
python3 scripts/dev-mock/jobs.py /tmp/shots [route names...] > /tmp/jobs.json   # 1440x900 and 390x844
node scripts/dev-mock/shot.mjs /tmp/jobs.json   # CDP_PORT=93xx for a second Chrome in parallel
```

- `mock-backend.mjs` answers `/api/settings` (`fixtures/settings-mock.json`; `SETUP=1` shows the
  wizard), `/api/history/*` (`fixtures/fakehist`), `/api/scales/*`, `/api/machine-profiles`, and
  `/ws` (every `req:*` gets its `res:*`, profiles from `src/mocks/profiles.json`, `evt:status` at
  4 Hz). Writes are acknowledged and ignored, except `displayRotated`, which
  `POST /api/settings` stores so it round-trips.
- `/api/history/*` stays because the calibration flow reads shot logs; the web app itself has no
  shot pages and no live machine view, so the scenarios below only show in the header status and
  in settings that depend on machine state.
- Scenario per browser through cookies: `am_scenario` (ready, heating, cooling, brewing, done,
  done-recovering, standby, shutdown, steam, steam-ready, water, water-run, grind, flush, weighing,
  warning, fault, offline-scale) and `am_t0` (shot start, epoch ms). In a browser console:
  `document.cookie='am_scenario=brewing'; document.cookie='am_t0='+(Date.now()-14000)`, then reload.
- Never point a dev server or these tools at a real machine.
