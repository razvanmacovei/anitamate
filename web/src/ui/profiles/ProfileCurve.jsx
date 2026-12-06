import { useId, useLayoutEffect, useMemo, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { COLORS } from '../tokens.js';
import {
  AXIS_MAX,
  curveAxes,
  finalWeightTarget,
  num,
  profileTimeline,
  pumpMode,
  roundTo,
} from './profileModel.js';

const PAD = { l: 40, t: 34, b: 30 };
const UNIT = { pressure: 'bar', flow: 'ml/s', power: '%' };
const TICKS = { pressure: [3, 6, 9, 12], flow: [2, 4, 6, 8, 10], power: [25, 50, 75, 100] };
const VALUE_STEP = { pressure: 0.1, flow: 0.1, power: 1 };

function timeGrid(duration) {
  if (duration <= 12) return { minor: 1, label: 2 };
  if (duration <= 70) return { minor: 5, label: 10 };
  if (duration <= 200) return { minor: 10, label: 30 };
  if (duration <= 600) return { minor: 30, label: 60 };
  return { minor: 60, label: 300 };
}

function axisTop(kind, values) {
  const base = AXIS_MAX[kind] ?? 12;
  const peak = Math.max(0, ...values);
  if (peak <= base) return base;
  const step = kind === 'power' ? 25 : kind === 'flow' ? 2 : 3;
  return Math.ceil(peak / step) * step;
}

/**
 * The profile editor's curve (plan 7.2): pressure (or flow, or power) over time in honey, 2 px,
 * over its honey 28 % to 0 area, as the panel draws a profile. No frame: latte values on the left
 * (flow on the right when a profile mixes both), a `hair` baseline with the seconds under it,
 * `hair` verticals between phases and the phase names above them. The selected phase sits on a
 * glass-soft band and its point is filled. Each phase's point is draggable: up / down sets the
 * target, left / right sets the ramp length (pro profiles, time ramps). Points are keyboard
 * sliders too.
 *
 * @param {object} props
 * @param {object[]} props.phases
 * @param {boolean} props.pro
 * @param {number} props.selected
 * @param {(index: number) => void} props.onSelect
 * @param {(index: number, phase: object) => void} props.onChangePhase
 * @param {number} [props.height=200]
 */
export function ProfileCurve({ phases, pro, selected, onSelect, onChangePhase, height = 200 }) {
  const { t } = useLingui();
  const gradientId = `pfc${useId().replace(/[^a-zA-Z0-9_-]/g, '')}`;
  const wrap = useRef(null);
  const svg = useRef(null);
  const [width, setWidth] = useState(0);
  const drag = useRef(null);

  useLayoutEffect(() => {
    const el = wrap.current;
    if (!el) return undefined;
    const measure = () => setWidth(Math.round(el.clientWidth));
    measure();
    const ro = new ResizeObserver(measure);
    ro.observe(el);
    return () => ro.disconnect();
  }, []);

  const timeline = useMemo(() => profileTimeline(phases), [phases]);
  const axes = curveAxes(timeline);
  const leftTop = axisTop(
    axes.left,
    timeline.phases.filter(p => p.kind === axes.left).flatMap(p => p.points.map(pt => pt[1])),
  );
  const rightTop = axes.right
    ? axisTop(
        axes.right,
        timeline.phases.filter(p => p.kind === axes.right).flatMap(p => p.points.map(pt => pt[1])),
      )
    : 0;
  const padR = axes.right ? 48 : 18;
  const plotW = Math.max(40, width - PAD.l - padR);
  const plotH = height - PAD.t - PAD.b;
  const xMax = Math.max(1, timeline.duration);
  const x = s => PAD.l + (s / xMax) * plotW;
  const axisOf = kind => (kind === axes.right ? 'right' : 'left');
  const topOf = kind => (axisOf(kind) === 'right' ? rightTop : leftTop);
  const scaleOf = kind => {
    // Power plotted on a pressure / flow axis is drawn as a share of that axis.
    if (kind === 'power' && axes.left !== 'power') return leftTop / 100;
    return 1;
  };
  const y = (v, kind) => {
    const top = kind === 'power' && axes.left !== 'power' ? leftTop : topOf(kind);
    const value = v * scaleOf(kind);
    return PAD.t + plotH - (Math.max(0, Math.min(top, value)) / top) * plotH;
  };
  const baseY = PAD.t + plotH;
  const grid = timeGrid(xMax);

  const toData = event => {
    const el = svg.current;
    if (!el) return null;
    const rect = el.getBoundingClientRect();
    return { px: event.clientX - rect.left, py: event.clientY - rect.top };
  };

  const valueFromY = (py, kind) => {
    const top = kind === 'power' && axes.left !== 'power' ? 100 : topOf(kind);
    const v = ((PAD.t + plotH - py) / plotH) * top;
    return v;
  };

  const canRamp = item => pro && (item.phase.transition?.target || 'time') === 'time';

  const applyValue = (item, raw) => {
    const phase = item.phase;
    const step = VALUE_STEP[item.kind];
    if (item.kind === 'power') {
      const v = Math.round(Math.max(1, Math.min(100, raw)));
      onChangePhase(item.index, { ...phase, pump: v });
      return;
    }
    const max = item.kind === 'pressure' ? Math.max(12, leftTop) : Math.max(10, topOf('flow'));
    const v = roundTo(Math.max(0, Math.min(max, Math.round(raw / step) * step)), step);
    onChangePhase(item.index, { ...phase, pump: { ...phase.pump, [item.kind]: v } });
  };

  const applyRamp = (item, seconds) => {
    const phase = item.phase;
    const s = Math.max(0, Math.min(item.duration, Math.round(seconds * 2) / 2));
    const transition = { ...(phase.transition || {}) };
    if (s < 0.25) {
      transition.type = 'instant';
      transition.duration = 0;
    } else {
      if (!transition.type || transition.type === 'instant') transition.type = 'linear';
      transition.duration = s;
    }
    onChangePhase(item.index, { ...phase, transition });
  };

  const onPointerDown = (event, item) => {
    event.preventDefault();
    event.currentTarget.setPointerCapture?.(event.pointerId);
    onSelect(item.index);
    const p = toData(event);
    drag.current = { item, startX: p?.px ?? 0, startY: p?.py ?? 0, axis: null };
  };
  const onPointerMove = event => {
    const d = drag.current;
    if (!d) return;
    const p = toData(event);
    if (!p) return;
    const dx = p.px - d.startX;
    const dy = p.py - d.startY;
    if (!d.axis) {
      if (Math.hypot(dx, dy) < 5) return;
      d.axis = Math.abs(dx) > Math.abs(dy) && canRamp(d.item) ? 'x' : 'y';
    }
    // Read the phase fresh: the parent re-renders with the edited phase on every move.
    const item = timeline.phases[d.item.index] ?? d.item;
    if (d.axis === 'y') applyValue(item, valueFromY(p.py, item.kind));
    else applyRamp(item, ((p.px - PAD.l) / plotW) * xMax - item.start);
  };
  const onPointerUp = event => {
    event.currentTarget.releasePointerCapture?.(event.pointerId);
    drag.current = null;
  };

  const onHandleKey = (event, item) => {
    const step = VALUE_STEP[item.kind];
    const big = event.shiftKey || event.key === 'PageUp' || event.key === 'PageDown';
    const current = item.kind === 'power' ? item.target : item.handle.value;
    if (event.key === 'ArrowUp' || event.key === 'PageUp') {
      event.preventDefault();
      applyValue(item, current + (big ? step * 10 : step));
    } else if (event.key === 'ArrowDown' || event.key === 'PageDown') {
      event.preventDefault();
      applyValue(item, current - (big ? step * 10 : step));
    } else if ((event.key === 'ArrowRight' || event.key === 'ArrowLeft') && canRamp(item)) {
      event.preventDefault();
      const dir = event.key === 'ArrowRight' ? 1 : -1;
      applyRamp(item, item.rampEnd + dir * (big ? 2 : 0.5));
    }
  };

  const weight = finalWeightTarget(phases);
  const weightItem = weight ? timeline.phases[weight.phaseIndex] : null;
  const leftUnit = UNIT[axes.left];

  const pathOf = item => {
    const pts = item.points.map(([s, v]) => `${x(s).toFixed(1)},${y(v, item.kind).toFixed(1)}`);
    return pts.join(' ');
  };
  const areaOf = item =>
    `${pathOf(item)} ${x(item.end).toFixed(1)},${baseY} ${x(item.start).toFixed(1)},${baseY}`;
  // A phase name is drawn above its phase only when it fits there (about 7 px a character).
  const nameFits = (item, name) => x(item.end) - x(item.start) >= name.length * 7 + 12;

  // The stop note sits above the end of the curve, or under it when the curve runs at the top
  // (the phase names live there).
  const endY = weightItem
    ? y(weightItem.points[weightItem.points.length - 1][1], weightItem.kind)
    : 0;
  const noteY = endY - 14 < PAD.t + 6 ? endY + 24 : endY - 14;

  const label = t`Profile curve, ${timeline.phases.length} phases, ${Math.round(xMax)} seconds`;

  return (
    <div ref={wrap} className='pf-curve' style={{ height: `${height}px` }}>
      {width > 0 && (
        <svg
          ref={svg}
          width={width}
          height={height}
          viewBox={`0 0 ${width} ${height}`}
          role='group'
          aria-label={label}
          className='pf-curve__svg'
        >
          <defs>
            <linearGradient
              id={gradientId}
              x1='0'
              y1={PAD.t}
              x2='0'
              y2={baseY}
              gradientUnits='userSpaceOnUse'
            >
              <stop offset='0' stop-color={COLORS.honey} stop-opacity='0.28' />
              <stop offset='1' stop-color={COLORS.honey} stop-opacity='0' />
            </linearGradient>
          </defs>

          {/* Phase bands: click to select; the selected one is glass-soft */}
          {timeline.phases.map(item => (
            <rect
              key={`a${item.index}`}
              x={x(item.start)}
              y={PAD.t - 8}
              width={Math.max(0, x(item.end) - x(item.start))}
              height={plotH + 8}
              fill={item.index === selected ? COLORS.glassSoft : 'transparent'}
              className='pf-curve__area'
              onClick={() => onSelect(item.index)}
            />
          ))}

          {/* Phase names */}
          {timeline.phases.map(item => {
            const name = item.phase.name || t`Phase ${item.index + 1}`;
            if (!nameFits(item, name)) return null;
            return (
              <text
                key={`n${item.index}`}
                x={(x(item.start) + x(item.end)) / 2}
                y={PAD.t - 16}
                text-anchor='middle'
                className={`pf-curve__name ${item.index === selected ? 'pf-curve__name--on' : ''}`}
                pointer-events='none'
              >
                {name}
              </text>
            );
          })}

          {/* Left values */}
          <text x={PAD.l - 12} y={PAD.t - 16} text-anchor='end' className='pf-curve__axis'>
            {leftUnit}
          </text>
          {TICKS[axes.left]
            .filter(v => v <= leftTop)
            .concat(leftTop > AXIS_MAX[axes.left] ? [leftTop] : [])
            .map(v => {
              const yy = PAD.t + plotH - (v / leftTop) * plotH;
              return (
                <text
                  key={`l${v}`}
                  x={PAD.l - 12}
                  y={yy + 4}
                  text-anchor='end'
                  className='pf-curve__axis'
                >
                  {v}
                </text>
              );
            })}

          {/* Right values (flow, when mixed with pressure) */}
          {axes.right && (
            <>
              <text
                x={PAD.l + plotW + 12}
                y={PAD.t - 16}
                text-anchor='start'
                className='pf-curve__axis'
              >
                {UNIT[axes.right]}
              </text>
              {TICKS[axes.right]
                .filter(v => v <= rightTop)
                .map(v => {
                  const yy = PAD.t + plotH - (v / rightTop) * plotH;
                  return (
                    <text
                      key={`r${v}`}
                      x={PAD.l + plotW + 12}
                      y={yy + 4}
                      text-anchor='start'
                      className='pf-curve__axis'
                    >
                      {v}
                    </text>
                  );
                })}
            </>
          )}

          {/* Baseline and seconds */}
          <line
            x1={PAD.l}
            x2={PAD.l + plotW}
            y1={baseY}
            y2={baseY}
            stroke={COLORS.hair}
            stroke-width='1'
          />
          {Array.from({ length: Math.floor(xMax / grid.label) + 1 }, (_, k) => k * grid.label).map(
            s => (
              <text
                key={`t${s}`}
                x={x(s)}
                y={baseY + 22}
                text-anchor={s === 0 ? 'start' : 'middle'}
                className='pf-curve__axis'
              >
                {`${s} s`}
              </text>
            ),
          )}

          {/* Phase boundaries */}
          {timeline.phases.slice(1).map(item => (
            <line
              key={`b${item.index}`}
              x1={x(item.start)}
              x2={x(item.start)}
              y1={PAD.t - 8}
              y2={baseY}
              stroke={COLORS.hair}
              stroke-width='1'
            />
          ))}

          {/* Area, then the trace */}
          {timeline.phases.map(item => (
            <polygon
              key={`f${item.index}`}
              points={areaOf(item)}
              fill={`url(#${gradientId})`}
              pointer-events='none'
            />
          ))}
          {timeline.phases.map(item => (
            <polyline
              key={`p${item.index}`}
              points={pathOf(item)}
              fill='none'
              stroke={COLORS.honey}
              stroke-width='2'
              stroke-linejoin='round'
              stroke-linecap='round'
              pointer-events='none'
            />
          ))}

          {/* Stop note */}
          {weightItem && (
            <text
              x={Math.min(x(weightItem.end), PAD.l + plotW)}
              y={noteY}
              text-anchor='end'
              className='pf-curve__note'
            >
              {t`stops at ${weight.value} g`}
            </text>
          )}

          {/* Draggable points */}
          {timeline.phases
            .filter(item => item.kind !== 'off')
            .map(item => {
              const cx = x(item.handle.t);
              const cy = y(item.kind === 'power' ? item.target : item.handle.value, item.kind);
              const active = item.index === selected;
              const name = item.phase.name || t`Phase ${item.index + 1}`;
              const unit = UNIT[item.kind];
              const value = item.kind === 'power' ? item.target : roundTo(item.handle.value, 0.1);
              const held = pumpMode(item.phase).startsWith('hold');
              return (
                <g
                  key={`h${item.index}`}
                  className='pf-curve__handle'
                  role='slider'
                  tabIndex={0}
                  aria-label={t`${name}, target`}
                  aria-valuenow={value}
                  aria-valuemin={0}
                  aria-valuemax={item.kind === 'power' ? 100 : topOf(item.kind)}
                  aria-valuetext={`${value} ${unit}${held ? `, ${t`kept from the previous phase`}` : ''}${canRamp(item) ? `, ${t`ramp ${num(item.rampEnd)} s`}` : ''}`}
                  onPointerDown={e => onPointerDown(e, item)}
                  onPointerMove={onPointerMove}
                  onPointerUp={onPointerUp}
                  onPointerCancel={onPointerUp}
                  onKeyDown={e => onHandleKey(e, item)}
                  onFocus={() => onSelect(item.index)}
                >
                  <circle cx={cx} cy={cy} r='22' fill='transparent' />
                  <circle
                    cx={cx}
                    cy={cy}
                    r={active ? 6 : 5}
                    fill={active ? COLORS.honey : COLORS.ground}
                    stroke={COLORS.honey}
                    stroke-width='1.5'
                    className='pf-curve__dot'
                  />
                </g>
              );
            })}
        </svg>
      )}
    </div>
  );
}
