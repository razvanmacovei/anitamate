import { SideArc, arcScaleFor, sideArcBox, sideArcTop } from './SideArc.jsx';

/**
 * The dashboard instrument: both side arcs around one centre, the live values at the arcs' top
 * ends, and free content in the middle (spec 5.3). Layout only; the page decides what goes inside.
 *
 * The box is exactly as wide as the two arcs and at least as tall as the arcs plus room for the
 * arc-end values above them. Children are centred horizontally and laid out top to bottom inside
 * the box; use `contentClassName` to position them (for example `justify-center` or a top
 * padding). Content taller than the arcs grows the box, so what follows is pushed down instead
 * of being overlapped.
 *
 * @param {object} props
 * @param {number} [props.radius=166] desktop 300, phone 166 (spec 5.3), setup test 140
 * @param {object} [props.left] SideArc props for the temperature arc (value, setpoint, state, ...)
 * @param {object} [props.right] SideArc props for the pressure arc
 * @param {preact.ComponentChildren} [props.leftValue] node shown at the top end of the left arc,
 *   right-aligned, e.g. <Numeral value={92.6} decimals={1} unit='°C' class='text-arc' />
 * @param {preact.ComponentChildren} [props.rightValue] node at the top end of the right arc
 * @param {number} [props.valueSize] font size of the arc-end values, for the room reserved
 *   above the arcs; defaults to 34 (R >= 240) or 22
 * @param {string} [props.className]
 * @param {string} [props.contentClassName]
 * @param {preact.ComponentChildren} [props.children]
 */
export function Instrument({
  radius = 166,
  left = {},
  right = {},
  leftValue,
  rightValue,
  valueSize,
  className = '',
  contentClassName = '',
  children,
}) {
  const k = arcScaleFor(radius);
  const box = sideArcBox(radius, k);
  const desk = radius >= 240;
  const labelSize = valueSize ?? (desk ? 34 : 22);
  const gapX = desk ? 20 : 8; // spec: 20 / 22 px desktop; 8 px phone
  const lift = desk ? 0 : 8;
  const hasValues = leftValue != null || rightValue != null;
  const top = hasValues ? Math.max(0, labelSize + lift - (box.half - radius * 0.766)) : 0;

  const width = 2 * box.outer;
  const cx = box.outer;
  const cy = top + box.half;
  const end = sideArcTop(radius, 'right'); // x > 0, y < 0; mirrored for the left arc
  const valueBottom = cy + end.y - lift; // baseline box of the arc-end values sits on this line

  // Inner chord at the arc ends: content wider than this would touch the graduations.
  const inset = Math.ceil(box.outer - box.inner + 8);

  return (
    <div
      className={`am-instrument ${className}`}
      style={{ width: `${width}px`, minHeight: `${top + box.height}px` }}
    >
      <SideArc
        side='left'
        radius={radius}
        k={k}
        {...left}
        style={{ position: 'absolute', left: 0, top: `${top}px` }}
      />
      <SideArc
        side='right'
        radius={radius}
        k={k}
        {...right}
        style={{ position: 'absolute', right: 0, top: `${top}px` }}
      />
      {leftValue != null && (
        <div
          className='am-instrument__value'
          style={{
            right: `${cx + end.x + gapX}px`,
            top: `${valueBottom}px`,
            transform: 'translateY(-100%)',
            textAlign: 'right',
          }}
        >
          {leftValue}
        </div>
      )}
      {rightValue != null && (
        <div
          className='am-instrument__value'
          style={{
            left: `${cx + end.x + gapX + (desk ? 2 : 0)}px`,
            top: `${valueBottom}px`,
            transform: 'translateY(-100%)',
          }}
        >
          {rightValue}
        </div>
      )}
      <div
        className={`am-instrument__content ${contentClassName}`}
        style={{
          marginTop: `${top}px`,
          marginInline: `${inset}px`,
          minHeight: `${box.height}px`,
        }}
      >
        {children}
      </div>
    </div>
  );
}
