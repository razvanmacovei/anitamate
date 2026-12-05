import { useEffect, useRef, useState } from 'preact/hooks';
import { autoUpdate, computePosition, flip, offset, shift } from '@floating-ui/dom';
import { MOTION, prefersReducedMotion } from './tokens.js';

/**
 * A small deep panel anchored to its trigger (plan 3: the favourites list from the profile name,
 * row actions on desktop). Radius 16, no border, no shadow; items are cream words with a
 * glass-soft hover. Grows from the trigger: opacity + scale .96 to 1, 180 ms ease-out. Closes on
 * Escape and on a pointer down outside.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose
 * @param {{current: HTMLElement|null}} props.anchor ref to the trigger (give it aria-expanded)
 * @param {{current: HTMLElement|null}} [props.reference] what the panel is placed against, when
 *   that is not the trigger (Home places the favourites beside the Stage, clear of the hero)
 * @param {string} [props.placement] a Floating UI placement, e.g. 'bottom', 'right', 'top-start'
 * @param {string[]} [props.fallbackPlacements] where to go when the placement does not fit
 * @param {string} [props.ariaLabel]
 * @param {string} [props.className]
 */
export function Popover({
  open,
  onClose,
  anchor,
  reference,
  placement = 'bottom',
  fallbackPlacements,
  ariaLabel,
  className = '',
  children,
}) {
  const panel = useRef(null);
  const [mounted, setMounted] = useState(open);
  const [closing, setClosing] = useState(false);
  const wasMounted = useRef(open);
  wasMounted.current = mounted;
  const close = useRef(onClose);
  close.current = onClose;

  useEffect(() => {
    if (open) {
      setMounted(true);
      setClosing(false);
      return undefined;
    }
    if (!wasMounted.current) return undefined;
    setClosing(true);
    const timer = setTimeout(
      () => {
        setMounted(false);
        setClosing(false);
      },
      prefersReducedMotion() ? 120 : MOTION.modalOut,
    );
    return () => clearTimeout(timer);
  }, [open]);

  useEffect(() => {
    const el = panel.current;
    const ref = reference?.current ?? anchor?.current;
    if (!mounted || !el || !ref) return undefined;
    const update = () =>
      computePosition(ref, el, {
        placement,
        strategy: 'fixed',
        middleware: [
          offset(8),
          flip(fallbackPlacements ? { fallbackPlacements } : undefined),
          shift({ padding: 12 }),
        ],
      }).then(({ x, y, placement: final }) => {
        el.style.left = `${x}px`;
        el.style.top = `${y}px`;
        el.dataset.side = final.split('-')[0];
      });
    return autoUpdate(ref, el, update);
  }, [mounted, placement, anchor, reference, fallbackPlacements]);

  useEffect(() => {
    if (!open) return undefined;
    const onPointer = event => {
      if (panel.current?.contains(event.target) || anchor?.current?.contains(event.target)) return;
      close.current?.();
    };
    const onKey = event => {
      if (event.key !== 'Escape') return;
      close.current?.();
      anchor?.current?.focus?.();
    };
    document.addEventListener('pointerdown', onPointer);
    document.addEventListener('keydown', onKey);
    requestAnimationFrame(() => {
      const first = panel.current?.querySelector(
        'button:not(:disabled), a[href], [tabindex]:not([tabindex="-1"])',
      );
      (first ?? panel.current)?.focus?.();
    });
    return () => {
      document.removeEventListener('pointerdown', onPointer);
      document.removeEventListener('keydown', onKey);
    };
  }, [open, anchor]);

  if (!mounted) return null;
  return (
    <div
      ref={panel}
      role='dialog'
      aria-label={ariaLabel}
      tabIndex={-1}
      className={`am-popover ${className}`}
      data-state={closing ? 'closing' : 'open'}
    >
      {children}
    </div>
  );
}
