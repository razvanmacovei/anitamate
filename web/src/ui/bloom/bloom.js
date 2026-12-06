/* The Bloom: one flower of translucent cream circles (plan section 4). A line-for-line ES module
 * port of the prototype's renderer (scratchpad v2/anim-bloom.js, the same one the panel draws), with
 * two changes: paintBloom takes the hollow and the scrims from its argument (defaults: the
 * prototype's), and it draws into a canvas of any pixel size (k = width / 480), leaving the device
 * pixel ratio to the caller.
 *
 * Fill only. No outlines: where the 7 petals overlap they build up like 1 - (1 - a)^n, and those
 * overlaps draw the petal edges by themselves (as on the Meraki).
 *
 * paintBloom(canvas, b): b = { p, rot, breath, fill, mix, alpha, swell, hollow, scrims }
 *   p       openness: 0 = closed bud (reach 64), 1 = petals reach r 212 (the target)
 *   rot     turn in radians
 *   breath  0..1, the 4 s breath, already evaluated (0 = still)
 *   fill    per-petal fill alpha (0.06 quiet, 0.10 brewing)
 *   mix     0 = the hollow behind the hero, 1 = the shot's scrims; blended
 *   alpha   overall strength 0..1
 *   swell   size multiplier (the one "ready" swell), default 1
 *   hollow, scrims  [[cx, cy, rx, ry, alpha], ...] in the 480 design space
 */

export const BLOOM = Object.freeze({
  N: 7, // petals
  R_BUD: 64, // outer reach of the closed bud
  R_OPEN: 212, // outer reach at the target (inside the side arcs at r 228)
  GROW: 0.7, // reach = bud + (open - bud) * p^GROW
  K_BUD: 0.24, // petal offset / petal radius when closed
  K_OPEN: 0.74, // ... when open
  FILL_A: 0.1, // per-petal fill alpha while brewing (7 overlaps at the heart = 52 %)
  FILL_REST: 0.06, // per-petal fill alpha on the quiet screens
  TURN: 1.2, // degrees per second
  TURN_STOP_TAU: 0.4, // after Stop the turn eases out with this time constant (s)
  BREATH_T: 4.0, // seconds per breath
  BREATH_A: 0.06, // breath amplitude (fraction of reach)
  SPIRAL_D: 0.5,
  SPIRAL_R: 0.12,
  SPIRAL_A: 0.4, // the closed bud is a slight spiral that straightens as it opens
  R_HEART: 84,
  HEART_P: 0.5,
  HEART_A: 0.06, // the heart: a small half-open rosette at the centre, appears as p grows
  P_REST: 0.36, // openness at rest
  SWELL_T: 1.4, // the ready swell: seconds
  SWELL_SIZE: 0.06, // +6 % size
  SWELL_STRENGTH: 0.4, // +40 % strength
  HOLLOW: [[240, 250, 139, 96, 0.85]], // quiet screens: soft hollow behind the hero numeral
  SCRIM: [
    [240, 304, 200, 84, 0.8],
    [240, 64, 124, 30, 0.85],
  ], // brewing: behind "27 s | 31.0 g" and the phase word
  CREAM: '246,232,216',
});

export const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));
export const smooth = (a, b, v) => {
  const x = clamp((v - a) / (b - a));
  return x * x * (3 - 2 * x);
};

export function reachOf(p) {
  const B = BLOOM;
  return B.R_BUD + (B.R_OPEN - B.R_BUD) * Math.pow(clamp(p), B.GROW);
}

export function layout(p, reach, rot) {
  const B = BLOOM;
  const k = B.K_BUD + (B.K_OPEN - B.K_BUD) * p;
  const r = reach / (1 + k);
  const d = k * r;
  const u = Math.pow(1 - p, 1.5);
  const petals = [];
  for (let i = 0; i < B.N; i++) {
    const f = i / (B.N - 1);
    const di = d * (1 - u * f * B.SPIRAL_D);
    const ri = r * (1 - u * f * B.SPIRAL_R);
    const a = rot + (i * 2 * Math.PI) / B.N - Math.PI / 2 + u * f * B.SPIRAL_A;
    petals.push({ x: 240 + di * Math.cos(a), y: 240 + di * Math.sin(a), r: ri });
  }
  return petals;
}

/** The petals and the heart for an openness p, turn rot and a size multiplier m. */
export function shape(p, rot, m) {
  const B = BLOOM;
  return {
    reach: reachOf(p) * m,
    petals: layout(clamp(p), reachOf(p) * m, rot),
    heart: layout(B.HEART_P, B.R_HEART * m, -0.6 * rot + Math.PI / B.N),
  };
}

/** Shot geometry from data: s = { t, grams, target, tStop, reduced }. */
export function bloomGeometry(s) {
  const B = BLOOM;
  const p = clamp((s.grams || 0) / (s.target || 1));
  let rot = 0;
  if (!s.reduced) {
    const w = (B.TURN * Math.PI) / 180;
    const tau = B.TURN_STOP_TAU;
    rot =
      s.tStop != null && s.t > s.tStop
        ? w * (s.tStop + tau * (1 - Math.exp(-(s.t - s.tStop) / tau)))
        : w * s.t;
  }
  const breath = s.reduced
    ? 0
    : (1 - smooth(0, 0.05, p)) * (0.5 - 0.5 * Math.cos((2 * Math.PI * s.t) / B.BREATH_T));
  return { p, rot, breath };
}

export function scrims(ctx, list, k) {
  if (k <= 0.002 || !list?.length) return;
  ctx.globalCompositeOperation = 'destination-out';
  // [cx, cy, rx, ry, alpha, inner?]: solid out to `inner` (fraction of the radius), then a smooth
  // fall to nothing; without `inner`, the prototype's soft profile.
  for (const [cx, cy, rx, ry, a0, inner] of list) {
    const a = a0 * k;
    ctx.save();
    ctx.translate(cx, cy);
    ctx.scale(rx / ry, 1);
    const gr = ctx.createRadialGradient(0, 0, 0, 0, 0, ry);
    if (inner != null) {
      const i0 = clamp(inner, 0, 0.95);
      gr.addColorStop(0, `rgba(0,0,0,${a})`);
      gr.addColorStop(i0, `rgba(0,0,0,${a})`);
      for (const f of [0.25, 0.5, 0.75]) {
        const e = 1 - smooth(0, 1, f);
        gr.addColorStop(i0 + (1 - i0) * f, `rgba(0,0,0,${a * e})`);
      }
    } else {
      gr.addColorStop(0, `rgba(0,0,0,${a})`);
      gr.addColorStop(0.5, `rgba(0,0,0,${a * 0.75})`);
    }
    gr.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.fillStyle = gr;
    ctx.beginPath();
    ctx.arc(0, 0, ry, 0, 2 * Math.PI);
    ctx.fill();
    ctx.restore();
  }
  ctx.globalCompositeOperation = 'source-over';
}

export function paintBloom(el, b) {
  const B = BLOOM;
  const ctx = el.getContext('2d');
  const k = el.width / 480;
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  ctx.clearRect(0, 0, el.width, el.height);
  const alpha = b.alpha == null ? 1 : b.alpha;
  if (alpha <= 0.003) return null;
  ctx.setTransform(k, 0, 0, k, 0, 0);
  const m = (b.swell || 1) * (1 + B.BREATH_A * (b.breath || 0));
  const g = shape(b.p, b.rot || 0, m);
  const fill = (b.fill == null ? B.FILL_A : b.fill) * alpha;
  ctx.fillStyle = `rgba(${B.CREAM},${fill})`;
  for (const c of g.petals) {
    ctx.beginPath();
    ctx.arc(c.x, c.y, c.r, 0, 2 * Math.PI);
    ctx.fill();
  }
  const ha = B.HEART_A * alpha * clamp(b.p * 1.6) * (fill / (B.FILL_A * alpha || 1));
  if (ha > 0.002) {
    ctx.fillStyle = `rgba(${B.CREAM},${ha})`;
    for (const c of g.heart) {
      ctx.beginPath();
      ctx.arc(c.x, c.y, c.r, 0, 2 * Math.PI);
      ctx.fill();
    }
  }
  const mix = clamp(b.mix || 0);
  scrims(ctx, b.hollow ?? B.HOLLOW, 1 - mix);
  scrims(ctx, b.scrims ?? B.SCRIM, mix);
  return g;
}
