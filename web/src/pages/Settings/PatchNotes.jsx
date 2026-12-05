import { useCallback, useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { plural, t } from '@lingui/core/macro';
import { Markdown } from '../../components/Markdown.jsx';
import { Dialog } from '../../ui/Dialog.jsx';
import { Tabs } from '../../ui/Tabs.jsx';
import { TextLink } from '../../ui/Controls.jsx';
import { InlineNotice, Loading } from '../../ui/States.jsx';
import { Caption, Note } from '../../ui/settings/parts.jsx';

const API = 'https://api.github.com/repos/razvanmacovei/anitamate';

// `git describe` strings look like v1.8.0-12-gabc1234[-dirty]; a plain tag has no -g part. The device
// reports the latest version without its leading v (1.9.0), but the GitHub tag is v1.9.0.
const refOf = version => {
  const v = version?.replace(/-dirty$/, '');
  return v?.match(/-g([0-9a-f]+)$/)?.[1] ?? (/^\d/.test(v ?? '') ? `v${v}` : v);
};

async function gh(path) {
  const res = await fetch(`${API}/${path}`, {
    headers: { Accept: 'application/vnd.github+json' },
    signal: AbortSignal.timeout(20000), // a stalled request would otherwise keep loading forever
  });
  if (!res.ok)
    throw new Error(
      res.status === 403 ? 'GitHub rate limit reached' : `HTTP ${res.status} (${path})`,
    );
  return res.json();
}

// Unpaged, compare returns the newest 250 commits and total_commits; paging would not help, since
// page 1 always carries up to 300 file patches (MBs) and an older range belongs in the release tabs.
async function commitsSinceInstalled(installed, latest) {
  const base = refOf(installed);
  const head = refOf(latest);
  // An empty latestVersion means the device's update check failed or hasn't run yet, not "up to date".
  if (!base || !head) throw new Error(t`The firmware version is not known yet`);
  if (head === base) return { commits: [], total: 0 };
  const res = await gh(`compare/${base}...${head}`);
  return { commits: res.commits.reverse(), total: res.total_commits };
}

// feat(update)!: Subject -> { type: 'feat', scope: 'update', subject: 'Subject' }
const CONVENTIONAL = /^(\w+)(?:\(([^)]+)\))?!?:\s*(.*)$/;
const plainVersion = v => v?.replace(/^v/, '');

// Markdown renders plain elements; give its links and code the settings look.
const PROSE =
  'text-roast text-[15px] leading-[1.5] font-medium [&_a]:text-roast [&_a]:underline [&_a]:decoration-[var(--am-link-underline)] [&_a]:underline-offset-4 [&_code]:bg-well [&_code]:rounded-[4px] [&_code]:px-1 [&_h1]:font-display [&_h2]:font-display [&_h3]:font-display [&_h1]:text-ink [&_h2]:text-ink [&_h3]:text-ink [&_strong]:text-ink [&_strong]:font-semibold [&_ul]:list-disc [&_ul]:pl-5';

function CommitRow({ commit: c }) {
  const [title, ...rest] = c.commit.message.split('\n');
  const body = rest.join('\n').trim();
  const [, type, scope, subject] = title.match(CONVENTIONAL) ?? [null, null, null, title];
  const date = new Date(c.commit.author.date).toLocaleDateString();

  return (
    <li className='py-3'>
      <p className='text-ink m-0 text-[16px] leading-[1.35] font-semibold'>{subject}</p>
      <Caption className='mt-1 flex flex-wrap items-baseline gap-x-3 font-medium'>
        {type && <span>{scope ? `${type}, ${scope}` : type}</span>}
        <span>{c.commit.author.name}</span>
        <time dateTime={c.commit.author.date}>{date}</time>
        <a
          href={c.html_url}
          target='_blank'
          rel='noopener noreferrer'
          className='text-roast underline decoration-[var(--am-link-underline)] underline-offset-4'
        >
          {c.sha.slice(0, 7)}
        </a>
      </Caption>
      {body && (
        <details className='group mt-2'>
          <summary className='am-link cursor-pointer list-none [&::-webkit-details-marker]:hidden'>
            <span className='group-open:hidden'>
              <Trans>Details</Trans>
            </span>
            <span className='hidden group-open:inline'>
              <Trans>Hide details</Trans>
            </span>
          </summary>
          <div className={`mt-3 ${PROSE}`}>
            <Markdown text={body} />
          </div>
        </details>
      )}
    </li>
  );
}

function CommitList({ commits, total, from, to }) {
  if (!commits.length) {
    return (
      <Note>
        <Trans>No new commits since the installed version</Trans>
      </Note>
    );
  }
  const fromVersion = plainVersion(from);
  const toVersion = plainVersion(to);
  const shown = commits.length;
  return (
    <div>
      <Caption className='font-medium break-all'>
        {plural(total, {
          one: `# commit from ${fromVersion} to ${toVersion}`,
          other: `# commits from ${fromVersion} to ${toVersion}`,
        })}
        {total > shown && (
          <>
            {', '}
            <Trans>showing the newest {shown}</Trans>
          </>
        )}
      </Caption>
      <ul className='m-0 mt-2 list-none p-0'>
        {commits.map(c => (
          <CommitRow key={c.sha} commit={c} />
        ))}
      </ul>
    </div>
  );
}

function Release({ release }) {
  return (
    <div>
      <div className='flex flex-wrap items-baseline justify-between gap-x-6 gap-y-2'>
        <h3 className='text-h3 text-ink m-0'>{release.name || release.tag_name}</h3>
        <TextLink href={release.html_url} target='_blank' rel='noopener noreferrer'>
          <Trans>View on GitHub</Trans>
        </TextLink>
      </div>
      <div className={`mt-4 ${PROSE}`}>
        <Markdown text={release.body} />
      </div>
    </div>
  );
}

export function PatchNotes({ channel, installedVersion, latestVersion }) {
  const { t } = useLingui();
  const [isOpen, setOpen] = useState(false);
  const [tab, setTab] = useState('pending'); // nightly only: 'pending' | 'nightly' | 'stable'
  const [data, setData] = useState({});
  const [errors, setErrors] = useState({});

  const nightly = channel === 'nightly';
  const key = isOpen && (nightly ? tab : 'stable');
  // The versions are part of the key: "Check for updates" delivers a new latestVersion later.
  const cacheKey = key === 'pending' ? `pending:${installedVersion}:${latestVersion}` : key;

  // Fetch only what is shown (and only once per key) so we don't burn the unauthenticated GitHub rate limit.
  useEffect(() => {
    if (!key || data[cacheKey] !== undefined || errors[cacheKey]) return;
    setData(d => ({ ...d, [cacheKey]: null })); // null = in flight, so a tab switch doesn't refetch
    const load =
      key === 'pending'
        ? commitsSinceInstalled(installedVersion, latestVersion)
        : gh(key === 'stable' ? 'releases/latest' : 'releases/tags/nightly');
    load
      .then(result => setData(d => ({ ...d, [cacheKey]: result })))
      .catch(e => {
        setData(({ [cacheKey]: _, ...d }) => d);
        setErrors(es => ({ ...es, [cacheKey]: e.message }));
      });
  }, [key, cacheKey, data, errors, installedVersion, latestVersion]);

  const close = useCallback(() => setOpen(false), []);
  const open = () => {
    setTab('pending');
    setErrors({}); // reopening retries a failed load
    setOpen(true);
  };

  const current = cacheKey && data[cacheKey];
  const loadError = errors[cacheKey];
  const content = loadError ? (
    <InlineNotice tone='error'>{t`The release notes could not be loaded: ${loadError}`}</InlineNotice>
  ) : !current ? (
    <Loading />
  ) : key === 'pending' ? (
    <CommitList {...current} from={installedVersion} to={latestVersion} />
  ) : (
    <Release release={current} />
  );

  return (
    <>
      <TextLink onClick={open} aria-haspopup='dialog'>
        {t`Release notes`}
      </TextLink>

      <Dialog
        open={isOpen}
        onClose={close}
        title={t`Release notes`}
        className='w-[min(640px,100%)]'
      >
        {nightly && (
          <Tabs
            ariaLabel={t`Release notes`}
            value={tab}
            onChange={setTab}
            className='mb-4 flex-wrap gap-x-7 gap-y-1'
            items={[
              { value: 'pending', label: t`Since the last update` },
              { value: 'nightly', label: t`All nightly changes` },
              { value: 'stable', label: t({ message: 'Stable', context: 'update channel' }) },
            ]}
          />
        )}
        <div role={nightly ? 'tabpanel' : undefined}>{content}</div>
        <div className='mt-8'>
          <TextLink onClick={close}>{t`Close`}</TextLink>
        </div>
      </Dialog>
    </>
  );
}
