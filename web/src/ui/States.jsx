import { useEffect, useState } from 'preact/hooks';
import { Trans } from '@lingui/react/macro';
import { Glyph } from './Glyph.jsx';

/**
 * Nothing to show yet (spec: no boxes). A Fraunces h3 line, an optional roast sentence and an
 * optional action (usually a TextLink or a Pill).
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title e.g. t`No shots yet`
 * @param {preact.ComponentChildren} [props.children] one or two sentences, roast
 * @param {preact.ComponentChildren} [props.action]
 * @param {string} [props.className]
 */
export function EmptyState({ title, children, action, className = '' }) {
  return (
    <div className={`am-state ${className}`}>
      <h3 className='am-state__title'>{title}</h3>
      {children && <p className='am-state__body'>{children}</p>}
      {action && <div className='am-state__action'>{action}</div>}
    </div>
  );
}

/**
 * Something failed. The rust "!" ring (the panel's fault mark), a headline that always has a verb
 * ("The history could not be loaded"), what to do next, and an optional retry action.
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
      <Glyph name='bang' size={32} className='am-state__mark' />
      <h3 className='am-state__title'>{title}</h3>
      {children && <p className='am-state__body'>{children}</p>}
      {action && <div className='am-state__action'>{action}</div>}
    </div>
  );
}

/**
 * Quiet loading line. Appears only after 300 ms so fast loads never flash; no spinner, no loop.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} [props.children] defaults to "Loading"
 * @param {string} [props.className]
 */
export function Loading({ children, className = '' }) {
  const [shown, setShown] = useState(false);
  useEffect(() => {
    const timer = setTimeout(() => setShown(true), 300);
    return () => clearTimeout(timer);
  }, []);
  return (
    <div className={`am-loading ${className}`} role='status' aria-live='polite'>
      {shown ? children || <Trans>Loading</Trans> : null}
    </div>
  );
}

/**
 * An inline sentence with a small glyph, instead of a coloured alert box (spec 5.6 scales errors).
 * warning: roast "!" ; error: rust "!" ; info: no glyph.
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
      {tone !== 'info' && <Glyph name='alert' size={18} className='am-notice__glyph' />}
      <span>{children}</span>
    </p>
  );
}
