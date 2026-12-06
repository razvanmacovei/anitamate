import { Trans } from '@lingui/react/macro';
import { Dialog } from '../Dialog.jsx';
import { Pill, TextLink } from '../Controls.jsx';

/**
 * A destructive confirmation (plan 3): the question as the headline, one latte sentence, the
 * action as the solid capsule and "Cancel" as a word, all centred.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose
 * @param {preact.ComponentChildren} props.title
 * @param {preact.ComponentChildren} props.confirmLabel
 * @param {preact.ComponentChildren} [props.cancelLabel] defaults to "Cancel"
 * @param {() => void} props.onConfirm
 */
export function ConfirmDialog({
  open,
  onClose,
  title,
  confirmLabel,
  cancelLabel,
  onConfirm,
  children,
}) {
  return (
    <Dialog open={open} onClose={onClose} title={title}>
      {children && <p className='pf-confirm__body'>{children}</p>}
      <div className='am-dialog__actions'>
        <Pill onClick={onConfirm}>{confirmLabel}</Pill>
        <TextLink onClick={onClose}>{cancelLabel ?? <Trans>Cancel</Trans>}</TextLink>
      </div>
    </Dialog>
  );
}
