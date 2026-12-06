import { useLayoutEffect, useRef } from 'preact/hooks';
import { useLocation } from 'preact-iso';
import { useLingui } from '@lingui/react/macro';
import { BloomMark } from '../bloom/BloomMark.jsx';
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
 * Width of the centred page column for a route (tokens `--am-page-*`, plan 2.7): text 640 (the
 * machine, profiles, history, settings), form 520 (setup wizard), wide 1120 (analyzer, statistics,
 * the dev gallery). The machine's Stage (520) centres itself inside its 640 column, so the
 * sections under it get the full 640. The shell renders every page inside the column, so pages
 * only fill it.
 */
export function pageWidthOf(path = '/', setup = false) {
  if (setup || path.startsWith('/setup')) return 'form';
  if (path.startsWith('/analyzer') || path.startsWith('/statistics') || path.startsWith('/_ui'))
    return 'wide';
  return 'text';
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
 * The History / Analyzer / Statistics words, centred under the header (plan 6). The "Shots" h1 is
 * visually hidden: the section word in the nav already says where you are. Rendered by the shell
 * above the three pages, so the pages themselves start below it.
 */
export function ShotsNav({ path }) {
  const { t } = useLingui();
  return (
    <PageTitle
      title={t`Shots`}
      className='am-shots-nav'
      below={
        <Tabs
          variant='nav'
          ariaLabel={t`Shots`}
          value={shotsViewOf(path)}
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
 * The app frame (plan 6): a quiet header with the static Bloom mark and "AnitaMate" (left), the
 * four section words centred (from 600 px), and the status row of glyphs (right); under 600 px the
 * words move to an opaque band at the bottom. The page sits in <main>, in one centred column. The
 * setup wizard gets the bare frame (mark and wordmark centred, no nav, no status).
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
          <BloomMark size={28} fill={0.2} className='am-brand__mark' />
          <span className='am-brand__word' aria-hidden='true'>
            AnitaMate
          </span>
        </a>
        {!bare && (
          <Tabs
            variant='nav'
            ariaLabel={t`Sections`}
            items={items}
            value={section}
            className='am-topnav'
          />
        )}
        {!bare && (
          <div className='am-header__status'>
            <HeaderStatus status={status} />
          </div>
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
            centered={false}
            className='am-bottom-nav__tabs'
          />
        </div>
      )}
    </div>
  );
}
