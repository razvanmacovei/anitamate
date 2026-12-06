import PropTypes from 'prop-types';
import { useLingui } from '@lingui/react/macro';
import { Capsule, Dialog, InlineNotice, TextLink } from '../../ui/index.js';
import { WARNING_LEVEL } from '../../utils/warnings.js';

// The panel's confirm overlay on the web (spec 5.3): centred on the deep ground, the active
// warnings as honey lines, "Brew anyway" as the one solid capsule and "Back" as a word. Escape and
// a click outside count as "Back".
export function BrewConfirmModal({ open, warnings, onBack, onIgnore }) {
  const { t } = useLingui();
  return (
    <Dialog open={open} onClose={onBack} title={t`Brew anyway?`}>
      <div className='flex flex-col items-center gap-3 text-center'>
        {warnings.map(w => (
          <InlineNotice key={w.key} tone={w.level === WARNING_LEVEL.ERROR ? 'error' : 'warning'}>
            {w.label}
          </InlineNotice>
        ))}
      </div>
      <div className='am-dialog__actions'>
        <Capsule onClick={onIgnore}>{t`Brew anyway`}</Capsule>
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
