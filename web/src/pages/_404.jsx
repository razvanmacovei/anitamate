import { Trans } from '@lingui/react/macro';
import { BloomMark, Numeral, TextLink } from '../ui/index.js';

export function NotFound() {
  return (
    <div className='flex min-h-[56dvh] flex-col items-center justify-center text-center'>
      <BloomMark size={96} />
      <Numeral value='404' dim className='text-hero mt-6' as='p' />
      <h1 className='text-section text-cream mt-5 mb-0'>
        <Trans>Page not found</Trans>
      </h1>
      <div className='mt-8'>
        <TextLink href='/'>
          <Trans>Back to the machine</Trans>
        </TextLink>
      </div>
    </div>
  );
}
