import PropTypes from 'prop-types';
import { useLingui } from '@lingui/react/macro';
import { Dialog, InlineNotice, Pill, TextLink } from '../../ui/index.js';
import { WARNING_LEVEL } from '../../utils/warnings.js';

// The panel's confirm overlay on the web (spec 5.3): centred on opaque paper, the active warnings
// as sentences, "Brew anyway" as the one pill and "Back" as a link. Escape and a click outside
// count as "Back".
export function BrewConfirmModal({ open, warnings, onBack, onIgnore }) {
  const { t } = useLingui();
  return (
    <Dialog open={open} onClose={onBack} title={t`Brew anyway?`}>
      <div className='flex flex-col gap-3'>
        {warnings.map(w => (
          <InlineNotice key={w.key} tone={w.level === WARNING_LEVEL.ERROR ? 'error' : 'warning'}>
            {w.label}
          </InlineNotice>
        ))}
      </div>
      <div className='mt-10 flex flex-wrap items-center gap-6'>
        <Pill onClick={onIgnore}>{t`Brew anyway`}</Pill>
        <TextLink onClick={onBack}>{t`Back`}</TextLink>
      </div>
    </Dialog>
  );
}

BrewConfirmModal.propTypes = {
  open: PropTypes.bool.isRequired,
  warnings: PropTypes.array.isRequired,
  onBack: PropTypes.func.isRequired,
  onIgnore: PropTypes.func.isRequired,
};
