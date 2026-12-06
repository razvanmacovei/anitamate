import assert from 'node:assert/strict';
import test from 'node:test';
import { WEIGHT_HEADROOM, weightArc } from '../src/pages/Home/weightArc.js';
import { angleOf, arcPath, point, SIDES, TICK, tickLine } from '../src/ui/arcGeometry.js';

const close = (a, b, eps = 0.01) => assert.ok(Math.abs(a - b) < eps, `${a} is not ${b}`);

test('weightArc on a scale: 0 to 1.25 x the target, honey below the target', () => {
  assert.deepEqual(weightArc({ target: 36, scale: true, weight: 18.4, volume: 0 }), {
    min: 0,
    max: 45,
    value: 18.4,
    setpoint: 36,
    moving: true,
    dashed: false,
  });
  assert.equal(WEIGHT_HEADROOM, 1.25);
});

test('weightArc at or past the target: cream (within 0.05 g counts as reached)', () => {
  assert.equal(weightArc({ target: 36, scale: true, weight: 35.96 }).moving, false);
  assert.equal(weightArc({ target: 36, scale: true, weight: 38.2 }).moving, false);
  assert.equal(weightArc({ target: 36, scale: true, weight: 35.9 }).moving, true);
});

test('weightArc without a scale: the estimated volume, dashed; nothing to estimate: tick only', () => {
  const est = weightArc({ target: 36, scale: false, weight: 0, volume: 20 });
  assert.equal(est.value, 20);
  assert.equal(est.dashed, true);
  assert.equal(est.moving, true);
  const none = weightArc({ target: 36, scale: false, weight: 0, volume: 0 });
  assert.equal(none.value, null);
  assert.equal(none.setpoint, 36);
  assert.equal(none.moving, false);
});

test('weightArc without a target yield: no arc; a missing scale reading counts as 0 g', () => {
  assert.equal(weightArc({ target: 0, scale: true, weight: 12 }), null);
  assert.equal(weightArc({ target: undefined, scale: true, weight: 12 }), null);
  assert.equal(weightArc({ target: 36, scale: true, weight: NaN }).value, 0);
  assert.equal(weightArc({ target: 36, scale: true, weight: -0.4 }).value, 0);
});

test('the right arc rises from the bottom (50 deg) to the top (-50 deg); the tick sits at 80 %', () => {
  const arc = weightArc({ target: 36, scale: true, weight: 0 });
  const right = SIDES.right;
  assert.equal(angleOf(right, 0, arc.min, arc.max), 50);
  assert.equal(angleOf(right, arc.max, arc.min, arc.max), -50);
  // 36 g of 45: 80 % of the 100 deg span above the bottom end.
  close(angleOf(right, arc.setpoint, arc.min, arc.max), -30);
  // Past the scale's top the fill stops at the end of the arc.
  assert.equal(angleOf(right, 60, arc.min, arc.max), -50);
});

test('the weight tick is 18 px across the arc on the Stage: r 219 to 237 around (240, 240)', () => {
  const t = tickLine(228, -30, 240, 240);
  const [x1, y1] = point(228 - TICK, -30, 240, 240);
  const [x2, y2] = point(228 + TICK, -30, 240, 240);
  close(t.x1, x1);
  close(t.y1, y1);
  close(t.x2, x2);
  close(t.y2, y2);
  close(Math.hypot(t.x2 - t.x1, t.y2 - t.y1), 18);
  // Upper right quadrant: right of the centre, above it (y down).
  assert.ok(t.x1 > 240 && t.y1 < 240);
});

test('the weight fill starts at the bottom end of the right arc and grows up', () => {
  const half = arcPath(228, 50, angleOf(SIDES.right, 18, 0, 45), 240, 240);
  // Drawn clockwise from the smaller angle: from the reading down to 50 deg.
  const [bx, by] = point(228, 50, 240, 240);
  assert.ok(half.endsWith(`${Math.round(bx * 100) / 100} ${Math.round(by * 100) / 100}`));
  assert.equal(arcPath(228, 50, angleOf(SIDES.right, 0, 0, 45), 240, 240), null);
});
