import { useEffect, useId, useRef, useState } from 'preact/hooks';
import { MOTION, prefersReducedMotion } from './tokens.js';

// Shared behaviour of Dialog and Sheet: a native <dialog> opened with showModal() (focus trap,
// Escape, inert page behind), kept mounted while its exit animation runs.
function useModal(open, onClose, exitMs) {
  const ref = useRef(null);
  const [state, setState] = useState(open ? 'open' : 'closed'); // open | closing | closed
  const returnFocus = useRef(null);

  useEffect(() => {
    const dialog = ref.current;
    if (!dialog) return undefined;
    if (open) {
      if (!dialog.open) {
        returnFocus.current = document.activeElement;
        dialog.showModal();
        document.documentElement.classList.add('am-lock');
      }
      setState('open');
      return undefined;
    }
    if (!dialog.open) {
      setState('closed');
      return undefined;
    }
    setState('closing');
    const timer = setTimeout(
      () => {
        dialog.close();
        document.documentElement.classList.remove('am-lock');
        setState('closed');
        returnFocus.current?.focus?.();
      },
      prefersReducedMotion() ? 120 : exitMs,
    );
    return () => clearTimeout(timer);
  }, [open, exitMs]);

  useEffect(
    () => () => {
      document.documentElement.classList.remove('am-lock');
    },
    [],
  );

  // Escape: let the owner decide (it flips `open`), so the exit animation still runs.
  const onCancel = event => {
    event.preventDefault();
    onClose?.();
  };

  return { ref, state, onCancel };
}

/**
 * Centred modal (plan 3): deep at 96 % covers the page (a hint of the ground shows through), the
 * content sits in the centred 520 px column, the title is Fraunces cream, centred. Actions go
 * centred under the content: one solid Capsule plus words. No shadow, no border.
 * Enter: opacity 0 + scale .96 to 1, 200 ms ease-out; exit 140 ms. Reduced motion: opacity only.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose called on Escape and outside clicks; set `open` to false
 * @param {preact.ComponentChildren} [props.title] h2 headline (Fraunces); a sentence with a verb
 * @param {string} [props.ariaLabel] when there is no title
 * @param {boolean} [props.dismissible=true] close on a click outside the content column
 * @param {string} [props.className] classes for the content column
 */
export function Dialog({
  open,
  onClose,
  title,
  ariaLabel,
  dismissible = true,
  className = '',
  children,
}) {
  const { ref, state, onCancel } = useModal(open, onClose, MOTION.modalOut);
  const titleId = `am-dialog-${useId()}`;
  const onClick = event => {
    if (dismissible && event.target === ref.current) onClose?.();
  };
  return (
    <dialog
      ref={ref}
      className='am-dialog'
      data-state={state}
      aria-label={title ? undefined : ariaLabel}
      aria-labelledby={title ? titleId : undefined}
      onCancel={onCancel}
      onClick={onClick}
    >
      {(open || state !== 'closed') && (
        <div className={`am-dialog__panel ${className}`}>
          {title && (
            <h2 id={titleId} className='am-dialog__title'>
              {title}
            </h2>
          )}
          {children}
        </div>
      )}
    </dialog>
  );
}

/**
 * Bottom sheet for phone pickers (plan 3): an opaque deep band rising from the bottom edge, radius
 * 24 on the top corners, a 28 x 2 cream handle, safe-area aware. Enter 320 ms drawer curve, exit
 * 220 ms. On desktop use a Popover or a Dialog instead.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose
 * @param {preact.ComponentChildren} [props.title] h3 headline
 * @param {string} [props.ariaLabel]
 * @param {string} [props.className]
 */
export function Sheet({ open, onClose, title, ariaLabel, className = '', children }) {
  const { ref, state, onCancel } = useModal(open, onClose, MOTION.sheetOut);
  const titleId = `am-sheet-${useId()}`;
  const onClick = event => {
    if (event.target === ref.current) onClose?.();
  };
  return (
    <dialog
      ref={ref}
      className='am-sheet'
      data-state={state}
      aria-label={title ? undefined : ariaLabel}
      aria-labelledby={title ? titleId : undefined}
      onCancel={onCancel}
      onClick={onClick}
    >
      {(open || state !== 'closed') && (
        <div className={`am-sheet__panel ${className}`}>
          <span className='am-sheet__handle' aria-hidden='true' />
          {title && (
            <h3 id={titleId} className='am-sheet__title'>
              {title}
            </h3>
          )}
          {children}
        </div>
      )}
    </dialog>
  );
}
