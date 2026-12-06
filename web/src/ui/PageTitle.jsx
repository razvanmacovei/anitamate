/**
 * Page title (plan 3), centred. On section pages the nav already says where you are, so the h1 is
 * visually hidden by default; `visible` shows it as a content title (Fraunces, the `title` token:
 * a profile's name, the setup question). Actions (words) sit centred under it, then the optional
 * sub-navigation.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title
 * @param {boolean} [props.visible=false] draw the h1 (content titles); hidden otherwise
 * @param {preact.ComponentChildren} [props.actions] TextLinks, centred, gap handled here
 * @param {preact.ComponentChildren} [props.below] e.g. <Tabs variant='nav' ... />
 * @param {'md'|'lg'} [props.size] kept for old call sites; ignored
 * @param {string} [props.className]
 */
export function PageTitle({ title, visible = false, actions, below, className = '' }) {
  return (
    <header className={`am-page-title ${className}`}>
      <h1 className={visible ? 'am-page-title__h1' : 'sr-only'}>{title}</h1>
      {actions && <div className='am-page-title__actions'>{actions}</div>}
      {below && <div className='am-page-title__below'>{below}</div>}
    </header>
  );
}
