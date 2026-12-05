/**
 * Page title row (spec 5.4 to 5.6): h1 in Fraunces (36 phone, 40 desktop, 44 with size="lg") and
 * text links on the right, baseline aligned. Optional sub-navigation words under it.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title
 * @param {preact.ComponentChildren} [props.actions] TextLinks, gap handled here
 * @param {preact.ComponentChildren} [props.below] e.g. <Tabs variant='nav' ... />
 * @param {'md'|'lg'} [props.size='md'] lg = profile editor name (44)
 * @param {string} [props.className]
 */
export function PageTitle({ title, actions, below, size = 'md', className = '' }) {
  return (
    <header className={`am-page-title ${className}`}>
      <div className='am-page-title__row'>
        <h1 className={size === 'lg' ? 'text-h1-sm desk:text-h1-lg' : 'text-h1-sm desk:text-h1'}>
          {title}
        </h1>
        {actions && <div className='am-page-title__actions'>{actions}</div>}
      </div>
      {below && <div className='am-page-title__below'>{below}</div>}
    </header>
  );
}
