import { Trans } from '@lingui/react/macro';
import { Pill } from '../ui/index.js';

export function NotFound() {
  return (
    <div className='flex min-h-[50dvh] flex-col items-center justify-center text-center'>
      <p className='font-display text-ink m-0 text-[76px] leading-none'>404</p>
      <h1 className='text-h2-sm desk:text-h2 text-roast mt-4'>
        <Trans>Page not found</Trans>
      </h1>
      <div className='mt-8'>
        <Pill href='/'>
          <Trans>Go Home</Trans>
        </Pill>
      </div>
    </div>
  );
}
