/**
 * EmptyState.jsx
 * The analyzer with nothing loaded (plan 7.3): the shared EmptyState (BloomMark, title, one latte
 * line) and, on keyboards, one quiet line with the keys. What Machine, Browser and View mean is
 * said where they are chosen (the library's source filter and the import mode switch).
 */
import { useLingui } from '@lingui/react/macro';
import { EmptyState as StateBlock, Loading } from '../../../ui/States.jsx';

export function EmptyState({ loading }) {
  const { t } = useLingui();
  if (loading) return <Loading />;

  return (
    <div className='mx-auto flex max-w-[640px] flex-col items-center pb-8 text-center'>
      <StateBlock title={t`No shot loaded`}>
        {t`Choose a shot above, or drop a shot file on it.`}
      </StateBlock>
      <p className='text-small text-latte mt-2 hidden sm:block'>
        {t`Keys: X opens the library, C compares, the arrows switch shots.`}
      </p>
    </div>
  );
}
