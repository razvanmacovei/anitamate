import { useEffect, useState } from 'preact/hooks';
import { Trans } from '@lingui/react/macro';
import { GmLogoIcon } from '../components/GmLogoIcon.jsx';
import { Capsule, TextLink } from '../ui/Controls.jsx';
import { Loading } from '../ui/States.jsx';
import { activeMachine, showMachineSetup } from './machines.js';

const SLOW_CONNECT_MS = 8000;

// Shown instead of the dashboard until the active machine's live connection has opened once.
export function ConnectionGate() {
  const current = activeMachine.value;
  const name = current.name;
  const host = current.host;
  const [slow, setSlow] = useState(false);

  useEffect(() => {
    const timer = setTimeout(() => setSlow(true), SLOW_CONNECT_MS);
    return () => clearTimeout(timer);
  }, []);

  return (
    <div className='bg-ground fixed inset-0 flex items-center justify-center pt-[env(safe-area-inset-top)] pr-[env(safe-area-inset-right)] pb-[env(safe-area-inset-bottom)] pl-[env(safe-area-inset-left)]'>
      <div className='flex max-w-sm flex-col items-center gap-5 p-6 text-center'>
        <GmLogoIcon width={72} height={72} />
        {slow ? (
          <>
            <h1 className='font-display text-section text-cream m-0'>
              <Trans>Can't reach {name}</Trans>
            </h1>
            <p className='text-small text-latte m-0'>
              <Trans>
                {host} isn't answering. Make sure the machine is on and your phone is on the same
                Wi-Fi network.
              </Trans>
            </p>
            <div className='flex flex-col items-center gap-3'>
              <Capsule onClick={() => window.location.reload()}>
                <Trans>Try again</Trans>
              </Capsule>
              <TextLink onClick={() => (showMachineSetup.value = true)}>
                <Trans>Choose another machine</Trans>
              </TextLink>
            </div>
          </>
        ) : (
          <>
            <Loading />
            <p className='text-body text-cream m-0'>
              <Trans>Connecting to {name}…</Trans>
            </p>
            <TextLink onClick={() => (showMachineSetup.value = true)}>
              <Trans>Cancel</Trans>
            </TextLink>
          </>
        )}
      </div>
    </div>
  );
}
