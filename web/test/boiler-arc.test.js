import assert from 'node:assert/strict';
import test from 'node:test';
import { ARC_SCALE, arcScale, boilerArc } from '../src/pages/Home/boilerArc.js';

test('arcScale is fixed per mode: steam has its own, the rest share the boiler scale', () => {
  assert.deepEqual(arcScale(2), ARC_SCALE.steam);
  for (const mode of [0, 1, 3, 4]) assert.deepEqual(arcScale(mode), ARC_SCALE.boiler);
  // The usual targets sit inside their scale, the steam maximum (165) too.
  assert.ok(93 < ARC_SCALE.boiler.max && 110 < ARC_SCALE.boiler.max);
  assert.ok(165 < ARC_SCALE.steam.max);
});

test('boilerArc heating: the fill is honey on its way to the tick', () => {
  assert.deepEqual(boilerArc({ mode: 1, current: 60, target: 93 }), {
    min: 20,
    max: 140,
    value: 60,
    setpoint: 93,
    moving: true,
  });
});

test('boilerArc at the target (within 1.5 degrees): cream', () => {
  assert.equal(boilerArc({ mode: 1, current: 92, target: 93 }).moving, false);
  assert.equal(boilerArc({ mode: 2, current: 134.6, target: 135 }).moving, false);
});

test('boilerArc above the target (cooling after steam): past the tick, honey', () => {
  const arc = boilerArc({ mode: 1, current: 128, target: 93 });
  assert.equal(arc.moving, true);
  assert.ok(arc.value > arc.setpoint);
  // 135 after steam still fits the brew scale, so the fill shows how far past the tick it is.
  assert.ok(135 < arc.max);
});

test('the scales match the panel: 93 at 61 % of the brew arc, 135 at 77 % of the steam arc', () => {
  const at = (v, s) => Math.round(((v - s.min) / (s.max - s.min)) * 100);
  assert.equal(at(93, ARC_SCALE.boiler), 61);
  assert.equal(at(135, ARC_SCALE.steam), 77);
});

test('boilerArc without a target or a reading: no tick, never honey', () => {
  assert.deepEqual(boilerArc({ mode: 0, current: 41, target: 0 }), {
    min: 20,
    max: 140,
    value: 41,
    setpoint: null,
    moving: false,
  });
  const none = boilerArc({ mode: 1, current: undefined, target: 93 });
  assert.equal(none.value, null);
  assert.equal(none.setpoint, 93);
  assert.equal(none.moving, false);
});
