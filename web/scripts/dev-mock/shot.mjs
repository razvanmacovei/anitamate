// Headless Chrome screenshots through CDP (the CLI clamps windows to 500 px wide).
// node shot.mjs <jobs.json>   (CDP_PORT picks the debugging port; default: a random free-ish port
// per run, so two runs never drive each other's Chrome)
// jobs: [{ out, url, width, height, scale, mobile, wait, scenario, offset, evals, tabs, fullPage, reducedMotion }]
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';

const CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const SP = process.env.SHOT_TMP || os.tmpdir();
const PORT = Number(process.env.CDP_PORT || 9400 + Math.floor(Math.random() * 500));
const jobs = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));

// Never attach to a Chrome someone else started on this port.
try {
  await fetch(`http://127.0.0.1:${PORT}/json/version`);
  console.error(`CDP port ${PORT} is already in use; set CDP_PORT to a free one`);
  process.exit(1);
} catch {
  // free
}

const chrome = spawn(
  CHROME,
  [
    '--headless=new',
    '--hide-scrollbars',
    `--remote-debugging-port=${PORT}`,
    `--user-data-dir=${SP}/chrome-cdp-v3-${PORT}`,
    '--no-first-run',
    'about:blank',
  ],
  { stdio: 'ignore' },
);

const sleep = ms => new Promise(r => setTimeout(r, ms));
async function targets() {
  for (let i = 0; i < 50; i++) {
    try {
      return await (await fetch(`http://127.0.0.1:${PORT}/json/list`)).json();
    } catch {
      await sleep(200);
    }
  }
  throw new Error('chrome did not start');
}

function connect(wsUrl) {
  const ws = new WebSocket(wsUrl);
  let id = 0;
  const pending = new Map();
  ws.onmessage = ev => {
    const m = JSON.parse(ev.data);
    if (m.id && pending.has(m.id)) {
      const { resolve, reject } = pending.get(m.id);
      pending.delete(m.id);
      m.error ? reject(new Error(JSON.stringify(m.error))) : resolve(m.result);
    }
  };
  const send = (method, params = {}) =>
    new Promise((resolve, reject) => {
      const i = ++id;
      pending.set(i, { resolve, reject });
      ws.send(JSON.stringify({ id: i, method, params }));
    });
  return new Promise(r => (ws.onopen = () => r({ send, ws })));
}

try {
  const list = await targets();
  const page = list.find(t => t.type === 'page');
  const { send, ws } = await connect(page.webSocketDebuggerUrl);
  await send('Page.enable');
  await send('Runtime.enable');
  for (const job of jobs) {
    const {
      out,
      url,
      width = 1440,
      height = 900,
      scale = 1,
      mobile = false,
      wait = 3500,
      scenario = 'ready',
      offset = 0,
      evals = [],
      fullPage = false,
      reducedMotion = false,
    } = job;
    const base = process.env.APP || 'http://localhost:5173';
    await send('Network.enable');
    await send('Network.setCookie', { name: 'am_scenario', value: scenario, url: base });
    await send('Network.setCookie', {
      name: 'am_t0',
      value: String(Date.now() + offset),
      url: base,
    });
    await send('Emulation.setDeviceMetricsOverride', {
      width,
      height,
      deviceScaleFactor: scale,
      mobile,
    });
    await send('Emulation.setEmulatedMedia', {
      features: [
        { name: 'prefers-reduced-motion', value: reducedMotion ? 'reduce' : 'no-preference' },
      ],
    });
    await send('Page.navigate', { url: 'about:blank' });
    await sleep(150);
    await send('Page.navigate', { url: `${process.env.APP || 'http://localhost:5173'}${url}` });
    await sleep(wait);
    // `tabs: n` presses Tab n times (real key events, so :focus-visible shows) for keyboard passes.
    for (let k = 0; k < (job.tabs || 0); k++) {
      await send('Input.dispatchKeyEvent', {
        type: 'keyDown',
        key: 'Tab',
        code: 'Tab',
        windowsVirtualKeyCode: 9,
      });
      await send('Input.dispatchKeyEvent', {
        type: 'keyUp',
        key: 'Tab',
        code: 'Tab',
        windowsVirtualKeyCode: 9,
      });
      await sleep(80);
    }
    for (const e of evals) {
      const r = await send('Runtime.evaluate', {
        expression: e.js,
        awaitPromise: true,
        returnByValue: true,
      });
      if (e.log) console.log('  eval:', JSON.stringify(r.result?.value));
      await sleep(e.wait ?? 800);
    }
    let clip;
    if (fullPage) {
      const m = await send('Page.getLayoutMetrics');
      const h = Math.ceil(m.cssContentSize.height);
      await send('Emulation.setDeviceMetricsOverride', {
        width,
        height: h,
        deviceScaleFactor: scale,
        mobile,
      });
      await sleep(400);
    }
    // A capture that never answers (a full-page resize can hang) fails the job, not the run.
    const shot = await Promise.race([
      send('Page.captureScreenshot', { format: 'png', clip }),
      sleep(30000).then(() => {
        throw new Error(`capture timed out: ${out}`);
      }),
    ]);
    fs.writeFileSync(out, Buffer.from(shot.data, 'base64'));
    console.log('wrote', out);
  }
  ws.close();
} finally {
  chrome.kill();
}
