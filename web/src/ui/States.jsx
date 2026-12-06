import { useEffect, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { Glyph } from './Glyph.jsx';
import { BloomMark } from './bloom/BloomMark.jsx';

/**
 * Nothing to show yet (plan 3): a static BloomMark (64 px), a Fraunces title, one latte line and an
 * optional action, all centred. No box.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title e.g. t`No shots yet`
 * @param {preact.ComponentChildren} [props.children] one short latte line
 * @param {preact.ComponentChildren} [props.action] usually a TextLink or a Capsule
 * @param {boolean} [props.mark=true] the BloomMark above the title
 * @param {string} [props.className]
 */
export function EmptyState({ title, children, action, mark = true, className = '' }) {
  return (
    <div className={`am-state ${className}`}>
      {mark && <BloomMark size={64} className='am-state__mark' />}
      <h3 className='am-state__title'>{title}</h3>
      {children && <p className='am-state__body'>{children}</p>}
      {action && <div className='am-state__action'>{action}</div>}
    </div>
  );
}

/**
 * Something failed: the honey alert glyph instead of the mark, a headline that always has a verb
 * ("The history could not be loaded"), what to do next, and an optional retry action. Centred.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title
 * @param {preact.ComponentChildren} [props.children]
 * @param {preact.ComponentChildren} [props.action] e.g. <TextLink onClick={retry}>Try again</TextLink>
 * @param {string} [props.className]
 */
export function ErrorState({ title, children, action, className = '' }) {
  return (
    <div className={`am-state am-state--error ${className}`} role='alert'>
      <Glyph name='alert' size={32} strokeWidth={1.6} className='am-state__glyph' />
      <h3 className='am-state__title'>{title}</h3>
      {children && <p className='am-state__body'>{children}</p>}
      {action && <div className='am-state__action'>{action}</div>}
    </div>
  );
}

/**
 * Quiet loading: three cream dots breathing (opacity only; still under reduced motion), centred.
 * Appears only after 300 ms so fast loads never flash. The text is for screen readers, or shown
 * under the dots when given.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} [props.children] visible text under the dots
 * @param {string} [props.className]
 */
export function Loading({ children, className = '' }) {
  const { t } = useLingui();
  const [shown, setShown] = useState(false);
  useEffect(() => {
    const timer = setTimeout(() => setShown(true), 300);
    return () => clearTimeout(timer);
  }, []);
  return (
    <div className={`am-loading ${className}`} role='status' aria-live='polite'>
      {shown ? (
        <>
          <span className='am-loading__dots' aria-hidden='true'>
            <i />
            <i />
            <i />
          </span>
          {children ? (
            <span className='am-loading__text'>{children}</span>
          ) : (
            <span className='sr-only'>{t`Loading`}</span>
          )}
        </>
      ) : null}
    </div>
  );
}

/**
 * An inline sentence with a small glyph, never a coloured box (plan 3): info latte with the info
 * glyph, warning honey with the alert glyph, error coral (17 px) with the alert glyph.
 *
 * @param {object} props
 * @param {'info'|'warning'|'error'} [props.tone='warning']
 * @param {string} [props.className]
 */
export function InlineNotice({ tone = 'warning', className = '', children }) {
  return (
    <p
      className={`am-notice am-notice--${tone} ${className}`}
      role={tone === 'info' ? undefined : 'alert'}
    >
      <Glyph name={tone === 'info' ? 'info' : 'alert'} size={20} className='am-notice__glyph' />
      <span>{children}</span>
    </p>
  );
}
