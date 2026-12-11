// AnitaMate web v3: stand-alone mock backend for `npm run dev` (vite proxies /api and /ws to :8080).
// Never talks to a real machine. Every write is acknowledged and ignored, except the settings in
// STORED_SETTINGS, which POST /api/settings keeps so they round-trip.
//   node mock-backend.mjs            -> http://localhost:8080 (then `npm run dev` in web/, open :5173)
//   Scenario per browser: cookie am_scenario=ready|heating|brewing|brewing-noscale|done|standby|steam|water|fault|offline-scale
//   and am_t0=<epoch ms the shot started> (shot.mjs sets both per job, so parallel runs never collide).
//   Fallback for all clients: GET /__scenario?name=...&offset=ms
import http from 'node:http';
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';

const HERE = path.dirname(new URL(import.meta.url).pathname);
const SP = path.join(HERE, 'fixtures');
const REPO = path.resolve(HERE, '../../..');
const PORT = Number(process.env.PORT || 8080);
const HIST = path.join(SP, 'fakehist');
const SETTINGS = JSON.parse(fs.readFileSync(path.join(SP, 'settings-mock.json'), 'utf8'));
SETTINGS.setupDone = process.env.SETUP === '1' ? false : true;
SETTINGS.emptyTankDistance = 200;
SETTINGS.fullTankDistance = 50;
SETTINGS.displayRotated ??= false;
// Booleans the mock remembers across POST /api/settings, parsed like the firmware ("1"/"true").
const STORED_SETTINGS = ['displayRotated'];
const PROFILES = JSON.parse(
  fs.readFileSync(path.join(REPO, 'web/src/mocks/profiles.json'), 'utf8'),
);
PROFILES.forEach((p, i) => {
  p.selected = i === 0;
  if (i < 3) p.favorite = true;
});

let scenario = process.env.SCENARIO || 'ready';
let t0 = Date.now();

function json(res, body, code = 200) {
  res.writeHead(code, { 'content-type': 'application/json' });
  res.end(JSON.stringify(body));
}

function cookieScenario(req) {
  const c = Object.fromEntries(
    (req.headers.cookie || '')
      .split(/;\s*/)
      .filter(Boolean)
      .map(kv => kv.split('=')),
  );
  return { name: c.am_scenario || scenario, t0: c.am_t0 ? Number(c.am_t0) : t0 };
}

async function storeSettings(req) {
  const chunks = [];
  for await (const chunk of req) chunks.push(chunk);
  const form = await new Response(Buffer.concat(chunks), {
    headers: { 'content-type': req.headers['content-type'] || '' },
  }).formData();
  for (const key of STORED_SETTINGS) {
    const value = form.get(key);
    if (value !== null) SETTINGS[key] = value === '1' || value === 'true';
  }
  console.log('POST /api/settings', Object.fromEntries(STORED_SETTINGS.map(k => [k, SETTINGS[k]])));
}

const server = http.createServer((req, res) => {
  const url = new URL(req.url, 'http://x');
  const p = url.pathname;
  const sc = cookieScenario(req);
  if (p === '/__scenario') {
    scenario = url.searchParams.get('name') || 'ready';
    t0 = Date.now() + Number(url.searchParams.get('offset') || 0);
    return res.end(`scenario ${scenario}\n`);
  }
  if (req.method === 'POST' && p === '/api/settings') {
    storeSettings(req).then(
      () => json(res, SETTINGS),
      err => json(res, { error: String(err) }, 400),
    );
    return;
  }
  if (req.method !== 'GET') {
    console.log('IGNORED', req.method, p);
    return json(res, { ok: true });
  }
  if (p === '/api/settings') return json(res, SETTINGS);
  if (p === '/api/scales/info')
    return json(
      res,
      sc.name === 'offline-scale' ? { connected: false } : { name: 'CFS-9002', connected: true },
    );
  if (p === '/api/scales/list') return json(res, []);
  if (p === '/api/machine-profiles') {
    const dir = path.join(REPO, 'web/src/data/machineProfiles');
    const id = url.searchParams.get('id');
    if (id) {
      const f = path.join(dir, `${id}.json`);
      return fs.existsSync(f)
        ? json(res, JSON.parse(fs.readFileSync(f, 'utf8')))
        : json(res, {}, 404);
    }
    return json(
      res,
      fs.readdirSync(dir).map(f => ({ id: f.replace('.json', ''), name: f.replace('.json', '') })),
    );
  }
  if (p.startsWith('/api/history/')) {
    const name = path.basename(p);
    const file = path.join(HIST, name);
    if (!fs.existsSync(file)) return json(res, {}, 404);
    let buf = fs.readFileSync(file);
    if (name === 'recent.bin') {
      const limit = Number(url.searchParams.get('limit') || 3);
      const count = Math.min(limit, buf.readUInt32LE(8));
      buf = Buffer.from(buf.subarray(0, 32 + 128 * count));
      buf.writeUInt32LE(count, 8);
    }
    res.writeHead(200, { 'content-type': 'application/octet-stream' });
    return res.end(buf);
  }
  json(res, {}, 404);
});

// ---- status frames per scenario ----
function phaseAt(t) {
  if (t < 8) return { l: 'Pre-infusion', s: 'infusion', p: t < 2 ? 1.3 * t : 2.6, pt: 2.6 };
  if (t < 11) return { l: 'Extraction', s: 'brew', p: 2.6 + 6.4 * ((t - 8) / 3), pt: 9 };
  return { l: 'Extraction', s: 'brew', p: 9 - 0.03 * (t - 11) + 0.15 * Math.sin(t * 1.3), pt: 9 };
}
function status({ name: scenario, t0 }) {
  const sel = PROFILES.find(p => p.selected) || PROFILES[0];
  const base = {
    m: 1,
    sys: { s: 'ready', m: '', c: 0 },
    ct: 92.9 + 0.05 * Math.sin(Date.now() / 3000),
    tt: 93,
    p: sel.label,
    puid: sel.id,
    bc: scenario !== 'offline-scale',
    scaleSource: scenario !== 'offline-scale' ? 'bluetooth' : 'inactive',
    sbat: 72,
    awl: true,
    tof: 95,
    bta: true,
    bt: 1,
    cp: true,
    db: false,
    cd: true,
    rssi: -58,
    lnk: 'wired',
    pr: 0,
    fl: 0,
    cw: 0,
    tw: 36,
    process: null,
    up: false,
  };
  const t = (Date.now() - t0) / 1000;
  switch (scenario) {
    case 'heating':
      return { ...base, ct: Math.min(92, 58 + t * 0.8) };
    case 'standby':
      return { ...base, m: 0, ct: 41, tt: 0 };
    case 'steam':
      return { ...base, m: 2, ct: Math.min(135, 118 + t), tt: 135 };
    case 'water':
      return { ...base, m: 3, tt: 90 };
    case 'fault':
      return { ...base, m: 0, sys: { s: 'error', m: 'Temperature error, restart...', c: 4 } };
    case 'cooling':
      return { ...base, ct: 97.4 };
    case 'shutdown':
      return { ...base, m: 0, ct: 78, tt: 0 };
    case 'steam-ready':
      return { ...base, m: 2, ct: 134.6, tt: 135 };
    case 'water-run':
      return {
        ...base,
        m: 3,
        tt: 90,
        ct: 90.2,
        process: {
          a: 1,
          s: 'brew',
          l: '',
          e: Math.round((t % 60) * 1000),
          u: 0,
          tt: 'time',
          pt: 0,
          pp: 0,
        },
      };
    case 'grind':
      return { ...base, m: 4 };
    case 'flush':
      return {
        ...base,
        process: {
          a: 1,
          s: 'brew',
          l: 'Flush',
          e: Math.round((t % 5) * 1000),
          u: 1,
          tt: 'time',
          pt: 5000,
          pp: 0,
        },
      };
    case 'weighing':
      return { ...base, cw: 18.4 };
    case 'warning':
      return { ...base, warn: [{ k: 'water', l: 1, a: true }] };
    case 'done-recovering':
      return { ...status({ name: 'done', t0 }), ct: 88.6 };
    case 'brewing-noscale': {
      // No scale: the firmware's estimated coffee volume stands in for the weight (dashed arc).
      const shot = status({ name: 'brewing', t0 });
      return { ...shot, bc: false, bta: false, scaleSource: 'inactive', cv: shot.cw, cw: 0 };
    }
    case 'brewing':
    case 'done': {
      const end = 28.4;
      let tt = t;
      const done = scenario === 'done' && tt > end;
      if (done) tt = end;
      if (tt < 0) return base;
      const ph = phaseAt(tt);
      const w = tt > 9 ? 36.4 * Math.pow((tt - 9) / (end - 9), 1.15) : 0;
      return {
        ...base,
        ct: 92.8 - 0.4 * Math.exp(-((tt - 12) ** 2) / 8),
        pr: done ? 0 : Math.max(0, ph.p),
        pt: ph.pt,
        fl: done ? 0 : tt < 2 ? 4 : tt < 8 ? 1 : 2.2,
        cw: Math.round(w * 10) / 10,
        process: {
          a: done ? 0 : 1,
          s: ph.s,
          l: done ? 'Finished' : ph.l,
          e: Math.round(tt * 1000),
          u: 0,
          tt: 'volumetric',
          pt: 36,
          pp: w,
        },
      };
    }
    default:
      return base;
  }
}

// ---- WebSocket: answer every req:* with res:* and plausible data; writes are ignored ----
function reply(m) {
  const tp = m.tp || '';
  const res = { tp: 'res:' + tp.slice(4), rid: m.rid };
  if (tp === 'req:profiles:list') return { ...res, profiles: PROFILES };
  if (tp === 'req:profiles:load')
    return { ...res, profile: PROFILES.find(p => p.id === m.id) || null };
  // The firmware answers with the saved profile and its id (WebSocketHandler.cpp); new ones get one.
  if (tp === 'req:profiles:save')
    return { ...res, profile: { ...m.profile, id: m.profile?.id || crypto.randomUUID() } };
  if (tp === 'req:history:notes:get') return { ...res, notes: {} };
  if (tp === 'req:ota-settings')
    return {
      ...res,
      displayVersion: 'v1.10.0-anita',
      controllerVersion: 'v1.10.0',
      latestVersion: 'v1.10.0',
      channel: 'latest',
      hardware: 'LilyGo T-RGB',
      displayUpdateAvailable: false,
      controllerUpdateAvailable: false,
    };
  if (tp === 'req:wifi:scan')
    return { ...res, networks: [{ ssid: 'Home', rssi: -52, secure: true }] };
  if (!/^req:(profiles:(list|load)|history:notes:get|ota-settings|status|ping)/.test(tp))
    console.log('WS IGNORED', tp);
  return res;
}
function frame(str) {
  const b = Buffer.from(str),
    n = b.length;
  let h;
  if (n < 126) h = Buffer.from([0x81, n]);
  else if (n < 65536) {
    h = Buffer.alloc(4);
    h[0] = 0x81;
    h[1] = 126;
    h.writeUInt16BE(n, 2);
  } else {
    h = Buffer.alloc(10);
    h[0] = 0x81;
    h[1] = 127;
    h.writeBigUInt64BE(BigInt(n), 2);
  }
  return Buffer.concat([h, b]);
}
function parser(onText, onClose) {
  let buf = Buffer.alloc(0);
  return chunk => {
    buf = Buffer.concat([buf, chunk]);
    while (buf.length >= 2) {
      const op = buf[0] & 0x0f;
      let len = buf[1] & 0x7f,
        off = 2;
      if (len === 126) {
        if (buf.length < 4) return;
        len = buf.readUInt16BE(2);
        off = 4;
      } else if (len === 127) {
        if (buf.length < 10) return;
        len = Number(buf.readBigUInt64BE(2));
        off = 10;
      }
      const masked = buf[1] & 0x80,
        mask = masked ? buf.subarray(off, off + 4) : null;
      if (masked) off += 4;
      if (buf.length < off + len) return;
      const data = Buffer.from(buf.subarray(off, off + len));
      if (mask) for (let i = 0; i < data.length; i++) data[i] ^= mask[i & 3];
      buf = buf.subarray(off + len);
      if (op === 0x1) onText(data.toString());
      else if (op === 0x8) onClose();
    }
  };
}
server.on('upgrade', (req, socket) => {
  const accept = crypto
    .createHash('sha1')
    .update(req.headers['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11')
    .digest('base64');
  socket.write(
    `HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`,
  );
  const send = o => socket.writable && socket.write(frame(JSON.stringify(o)));
  const sc = () => cookieScenario(req);
  send({ tp: 'evt:status', ...status(sc()) });
  const timer = setInterval(() => send({ tp: 'evt:status', ...status(sc()) }), 250);
  const close = () => {
    clearInterval(timer);
    socket.destroy();
  };
  socket.on(
    'data',
    parser(text => {
      try {
        send(reply(JSON.parse(text)));
      } catch {}
    }, close),
  );
  socket.on('close', close);
  socket.on('error', close);
});
server.listen(PORT, () => console.log('mock backend on', PORT, 'scenario', scenario));
