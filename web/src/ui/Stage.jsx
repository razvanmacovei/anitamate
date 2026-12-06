import { useEffect, useRef, useState } from 'preact/hooks';
import { SideArcShape, useArcLabel } from './SideArc.jsx';
import { GlyphButton } from './Controls.jsx';
import { BASELINE, MOTION } from './tokens.js';
import { useReducedMotion } from './useMediaQuery.js';

// The display's layout grammar, in the 480 design space (the prototype's constants).
export const STAGE = Object.freeze({
  status: 42,
  top: 80,
  name: 152,
  hero: 272,
  line: 316,
  pair: 328,
  disc: 394,
  handle: 454,
  sideX: [54, 426],
  sideY: 228,
  arcR: 228,
});

function StageArc(props) {
  const label = useArcLabel(
    props.side,
    props.value,
    props.state ?? 'ok',
    props.label,
    props.setpoint,
  );
  return (
    <g role='img' aria-label={label}>
      <SideArcShape cx={240} cy={240} radius={STAGE.arcR} {...props} />
    </g>
  );
}

/**
 * The Stage (plan section 5): a square that reproduces the display's 480 px layout, so Home reads
 * like the panel and the Bloom's scrims line up. Size: 520 px from 600 px wide when the viewport is
 * at least 760 px tall, else 480; phones min(100vw - 16 px, 480 px). It may be wider than its
 * column on phones: it centres itself with negative margins and never scrolls the page sideways.
 * `--u` on the element is one design unit in px (S / 480).
 *
 * Layers, back to front: the Bloom (pass it as `bloom`), the side arcs (`arcs`), the words and the
 * disc (children: StageText, StageAt, StageDisc, StageSides).
 *
 * @param {object} props
 * @param {number} [props.size] fixed side in px (the setup wizard's test step uses 320)
 * @param {{left?: object, right?: object}} [props.arcs] SideArcShape props per side: value,
 *   moving, dashed, state, min, max, setpoint (the target tick), label. Home: the boiler left,
 *   the cup weight right during a shot (round 9)
 * @param {preact.ComponentChildren} [props.bloom] usually <Bloom ... />
 * @param {string} [props.className]
 * Other props (role, aria-*) go to the root element: e.g. role='progressbar' during a shot.
 */
export function Stage({ size, arcs, bloom, className = '', style, children, ...rest }) {
  const sized = size ? { '--S': `${size}px`, ...style } : style;
  return (
    <div className={`am-stage ${className}`} style={sized} {...rest}>
      {bloom && <div className='am-stage__bloom'>{bloom}</div>}
      {arcs && (arcs.left || arcs.right) && (
        <svg className='am-stage__arcs' viewBox='0 0 480 480' focusable='false'>
          {/* The web has no round screen around the arcs: a hairline track stands in for it, so
              the arcs read as part of a dial and not as stray strokes beside the Bloom. */}
          <circle className='am-stage__track' cx='240' cy='240' r={STAGE.arcR} aria-hidden='true' />
          {arcs.left && <StageArc side='left' {...arcs.left} />}
          {arcs.right && <StageArc side='right' {...arcs.right} />}
        </svg>
      )}
      {children}
    </div>
  );
}

/**
 * Text placed on a baseline of the 480 design space, centred horizontally (or on `x`). Font size =
 * max(size x k, min). The top of the line box is y x k - baseline x size, with the measured
 * baselines (Fraunces 0.8615 em, Nunito 0.829 em).
 *
 * @param {object} props
 * @param {number} props.y baseline in design units (80 top line, 152 name, 272 hero, 316 line,
 *   328 pair)
 * @param {number} [props.x] centre in design units; default: the full width, centred
 * @param {'display'|'sans'} [props.font='sans']
 * @param {number} [props.size=20] font size in design units
 * @param {number} [props.min] smallest font size in px
 * @param {'div'|'p'|'span'|'h1'|'h2'|'button'} [props.as='div']
 * @param {string} [props.className] colour and the rest, e.g. 'text-latte'
 */
export function StageText({
  y,
  x,
  font = 'sans',
  size = 20,
  min = 0,
  as: Tag = 'div',
  className = '',
  style,
  children,
  ...rest
}) {
  const vars = {
    '--y': y,
    '--fs': size,
    '--fmin': `${min}px`,
    '--bl': font === 'display' ? BASELINE.display : BASELINE.sans,
    ...(x != null ? { '--x': x } : null),
    ...style,
  };
  return (
    <Tag
      className={`am-stage-text am-stage-text--${font} ${x != null ? 'am-stage-text--at' : ''} ${className}`}
      style={vars}
      {...rest}
    >
      {children}
    </Tag>
  );
}

/**
 * Anything centred on a point of the 480 design space.
 *
 * @param {object} props
 * @param {number} props.x
 * @param {number} props.y
 * @param {string} [props.className]
 */
export function StageAt({ x, y, className = '', style, children, ...rest }) {
  return (
    <div className={`am-stage-at ${className}`} style={{ '--x': x, '--y': y, ...style }} {...rest}>
      {children}
    </div>
  );
}

/**
 * The disc's place (240, 394), drawn 72 x k (at least 64 px), touched 88 px. It lives on its own
 * layer and never fades with the words. Children: one Disc. `x` moves it along the disc row (Done
 * puts two side by side, at 186 and 294).
 */
export function StageDisc({ x = 240, children, className = '' }) {
  return (
    <StageAt x={x} y={STAGE.disc} className={`am-stage-disc ${className}`}>
      {children}
    </StageAt>
  );
}

/**
 * The two side glyphs (x 54 and 426, y 228; inside at 70 and 410 under 360 px wide): − +, ‹ ›.
 * Each side is GlyphButton props ({ glyph, label, onClick, disabled, ... }) or a node.
 *
 * @param {object} props
 * @param {object|preact.ComponentChildren} [props.left]
 * @param {object|preact.ComponentChildren} [props.right]
 * @param {number} [props.opacity] e.g. 0.35 for the quiet ‹ › on the ready screen; full strength
 *   again on hover and keyboard focus, so the honey focus ring is never drawn faded
 */
export function StageSides({ left, right, opacity }) {
  const one = (side, item) => {
    if (!item) return null;
    const node =
      item && typeof item === 'object' && 'glyph' in item ? (
        <GlyphButton size={26} {...item} />
      ) : (
        item
      );
    return (
      <div
        className={`am-stage-at am-stage-side am-stage-side--${side}`}
        style={{ '--y': STAGE.sideY, ...(opacity != null ? { '--side-o': opacity } : null) }}
      >
        {node}
      </div>
    );
  };
  return (
    <>
      {one('l', left)}
      {one('r', right)}
    </>
  );
}

/**
 * Sequential word change (plan 5): when `swapKey` changes the old words fade out (120 ms), then the
 * new ones fade in (200 ms), never both at once. Reduced motion: the new words fade in over 150 ms.
 * Wrap only words with it: the disc, the arcs and the Bloom never fade.
 *
 * @param {object} props
 * @param {any} props.swapKey identity of the current words (e.g. the screen name)
 * @param {preact.ComponentChildren} props.children
 */
export function StageSwap({ swapKey, children }) {
  const reduced = useReducedMotion();
  const [shown, setShown] = useState({ key: swapKey, children });
  const [phase, setPhase] = useState('in');
  const latest = useRef(children);
  latest.current = children;

  useEffect(() => {
    if (swapKey === shown.key) return undefined;
    if (reduced) {
      setShown({ key: swapKey, children: latest.current });
      setPhase('in');
      return undefined;
    }
    setPhase('out');
    const timer = setTimeout(() => {
      setShown({ key: swapKey, children: latest.current });
      setPhase('in');
    }, MOTION.wordOut);
    return () => clearTimeout(timer);
  }, [swapKey, reduced, shown.key]);

  // Same words: always show the live children (values update in place).
  const content = swapKey === shown.key ? children : shown.children;
  return (
    <div className='am-stage-swap' data-phase={phase} key={shown.key}>
      {content}
    </div>
  );
}
