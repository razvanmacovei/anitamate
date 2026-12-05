import { Stage } from './Stage.jsx';

/**
 * A small Stage with the two v3 side arcs around free content (the setup wizard's test step). The
 * square's side is radius x 480 / 228, so the arcs sit at `radius`. Children are centred, in flow.
 * v3 has no arc-end values: `leftValue`, `rightValue` and `valueSize` are ignored (kept in the
 * signature so old call sites compile); show the reading inside instead.
 *
 * @param {object} props
 * @param {number} [props.radius=166] arc radius in px (setup test 140)
 * @param {object} [props.left] SideArc props for the temperature arc (value, moving, state)
 * @param {object} [props.right] SideArc props for the pressure arc
 * @param {string} [props.className]
 * @param {string} [props.contentClassName]
 * @param {preact.ComponentChildren} [props.children]
 */
export function Instrument({
  radius = 166,
  left = {},
  right = {},
  className = '',
  contentClassName = '',
  children,
}) {
  const size = Math.round((radius * 480) / 228);
  return (
    <Stage size={size} arcs={{ left, right }} className={`am-instrument ${className}`}>
      <div className={`am-instrument__content ${contentClassName}`}>{children}</div>
    </Stage>
  );
}
