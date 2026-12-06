# AnitaMate web app

The web app served by the display at `http://anitamate.local/`. Preact, Vite, Tailwind 4 and Lingui.

Use Node 22 (`nvm use` reads `../.nvmrc`), then `npm ci`.

| Command | What it does |
| --- | --- |
| `npm run dev` | Dev server at http://localhost:5173, proxies `/api` and `/ws` to `localhost:8080` |
| `npm run build` | Production build into `dist/` |
| `npm run lint:check` | ESLint |
| `node --test test/` | Unit tests |
| `npm run format` | Prettier |
| `npm run i18n:extract` | Collect new strings into `src/locales/` |

To work without a machine, start the mock backend first: see [scripts/dev-mock/README.md](scripts/dev-mock/README.md).

The firmware embeds this app through `scripts/build_webui.sh` at the repository root. The `/ws` messages and REST endpoints are a public contract (Home Assistant and other clients use them): add fields, do not rename or remove them.
