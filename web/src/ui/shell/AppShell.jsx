import { useLayoutEffect, useRef } from 'preact/hooks';
import { useLocation } from 'preact-iso';
import { useLingui } from '@lingui/react/macro';
import { GmLogoIcon } from '../../components/GmLogoIcon.jsx';
import { isApp } from '../../app/platform.js';
import { MachineSwitcher } from '../../app/MachineSwitcher.jsx';
import { Tabs } from '../Tabs.jsx';
import { TextLink } from '../Controls.jsx';
import { PageTitle } from '../PageTitle.jsx';
import { MOTION, prefersReducedMotion } from '../tokens.js';
import { HeaderStatus } from './HeaderStatus.jsx';
import { useHeaderStatus } from './useHeaderStatus.js';

/** Which top-level section a path belongs to (Machine, Profiles, Shots, Settings). */
export function sectionOf(path = '/') {
  if (path === '/' || path === '') return 'machine';
  if (path.startsWith('/profiles')) return 'profiles';
  if (path.startsWith('/history') || path.startsWith('/analyzer') || path.startsWith('/statistics'))
    return 'shots';
  if (
    path.startsWith('/settings') ||
    path.startsWith('/dashboard-settings') ||
    path.startsWith('/app-settings')
  )
    return 'settings';
  if (path.startsWith('/setup')) return 'setup';
  return null;
}

/**
 * Width of the centred page column for a route (tokens `--am-page-*`): wide (dashboard, profiles,
 * analyzer, statistics), split (settings index plus form), text (history, app settings), form
 * (setup wizard). The shell renders every page inside it, so pages only fill their column.
 */
export function pageWidthOf(path = '/', setup = false) {
  if (setup || path.startsWith('/setup')) return 'form';
  if (path.startsWith('/app-settings') || path.startsWith('/history')) return 'text';
  if (sectionOf(path) === 'settings') return 'split';
  return 'wide';
}

function shotsViewOf(path) {
  if (path.startsWith('/analyzer')) return 'analyzer';
  if (path.startsWith('/statistics')) return 'statistics';
  return 'history';
}

function useNavItems(update) {
  const { t } = useLingui();
  return [
    { value: 'machine', href: '/', label: t`Machine` },
    { value: 'profiles', href: '/profiles', label: t`Profiles` },
    { value: 'shots', href: '/history', label: t`Shots` },
    {
      value: 'settings',
      href: '/settings',
      label: t`Settings`,
      after: update ? (
        <span className='am-nav-dot' role='img' aria-label={t`Update available`} />
      ) : null,
    },
  ];
}

/**
 * "Shots" title with the History / Analyzer / Statistics words (spec 5.5). Rendered by the shell
 * above the three pages, so the pages themselves start below it.
 */
export function ShotsNav({ path }) {
  const { t } = useLingui();
  return (
    <PageTitle
      title={t`Shots`}
      className='mb-6'
      below={
        <Tabs
          variant='nav'
          ariaLabel={t`Shots`}
          value={shotsViewOf(path)}
          className='gap-7'
          items={[
            { value: 'history', href: '/history', label: t`History` },
            { value: 'analyzer', href: '/analyzer', label: t`Analyzer` },
            { value: 'statistics', href: '/statistics', label: t`Statistics` },
          ]}
        />
      }
    />
  );
}

/**
 * The app frame (spec 5.2): header with logo, wordmark, the four section words (desktop) and the
 * live status; a bottom word bar on phones; the page in <main> with the spec's gutters. The setup
 * wizard gets the bare header (no nav, no status).
 *
 * @param {object} props
 * @param {boolean} [props.setup] force the bare setup frame (setup wizard is showing)
 */
export function AppShell({ setup = false, children }) {
  const { t } = useLingui();
  const { path } = useLocation();
  const section = setup ? 'setup' : sectionOf(path);
  const bare = section === 'setup';
  const status = useHeaderStatus();
  const items = useNavItems(status.update);
  const main = useRef(null);
  const lastSection = useRef(section);

  // Route change between sections: content fades in, opacity only (spec 2.5). No slide.
  useLayoutEffect(() => {
    if (lastSection.current === section) return;
    lastSection.current = section;
    window.scrollTo(0, 0);
    main.current?.animate?.([{ opacity: 0 }, { opacity: 1 }], {
      duration: prefersReducedMotion() ? 120 : MOTION.route,
      easing: MOTION.easeOut,
    });
  }, [section]);

  return (
    <div className={`am-shell ${bare ? 'am-shell--bare' : ''}`}>
      <a href='#main' className='am-skip'>
        {t`Skip to content`}
      </a>
      <header className='am-header'>
        <a href='/' className='am-brand' aria-label={t`AnitaMate, machine`}>
          <span className='am-brand__logo'>
            <GmLogoIcon />
          </span>
          <span className='am-brand__word'>AnitaMate</span>
        </a>
        {!bare && (
          <Tabs
            variant='nav'
            ariaLabel={t`Sections`}
            items={items}
            value={section}
            indexWidth={18}
            className='am-topnav'
          />
        )}
        {!bare && (
          <>
            <div className='am-header__status am-header__status--desk'>
              <HeaderStatus status={status} />
            </div>
            <div className='am-header__status am-header__status--phone'>
              <HeaderStatus status={status} compact />
            </div>
          </>
        )}
      </header>

      {isApp && !bare && (
        <div className='am-app-bar'>
          <div className='am-app-bar__switcher'>
            <MachineSwitcher />
          </div>
          <TextLink href='/app-settings'>{t`App settings`}</TextLink>
        </div>
      )}

      <main id='main' ref={main} className='am-main' tabIndex={-1}>
        <div className={`am-page am-page--${pageWidthOf(path, setup)}`}>
          {section === 'shots' && <ShotsNav path={path} />}
          {children}
        </div>
      </main>

      {!bare && (
        <div className='am-bottom-nav'>
          <Tabs
            variant='nav'
            ariaLabel={t`Sections`}
            items={items}
            value={section}
            indexWidth={18}
            className='am-bottom-nav__tabs'
          />
        </div>
      )}
    </div>
  );
}
