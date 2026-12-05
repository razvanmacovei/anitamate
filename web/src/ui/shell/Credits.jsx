import { Trans } from '@lingui/react/macro';
import { TextLink } from '../Controls.jsx';

/**
 * Project credits and community links, centred, latte. Not placed by the shell: the Settings >
 * System page shows it at the bottom.
 */
export function Credits({ className = '' }) {
  return (
    <div className={`am-credits ${className}`}>
      <p className='text-small text-latte m-0'>
        <Trans>
          AnitaMate is built on GaggiMate, crafted in Italy by{' '}
          <a
            className='am-link am-link--inline'
            href='https://gaggimate.eu'
            target='_blank'
            rel='noreferrer noopener'
          >
            Caffinnova S.r.l.
          </a>
        </Trans>
      </p>
      <div className='am-credits__links'>
        <TextLink
          href='https://github.com/razvanmacovei/anitamate'
          target='_blank'
          rel='noreferrer'
        >
          GitHub
        </TextLink>
        <TextLink href='https://discord.gaggimate.eu/' target='_blank' rel='noreferrer'>
          Discord
        </TextLink>
      </div>
    </div>
  );
}
