import { Trans } from '@lingui/react/macro';
import { Dialog } from '../Dialog.jsx';
import { Pill, TextLink } from '../Controls.jsx';

/**
 * A destructive confirmation on paper: the question as the headline, one sentence, the action as
 * the pill and "Cancel" as a link.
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
      {children && <p className='text-body text-roast mt-3'>{children}</p>}
      <div className='mt-8 flex items-center gap-6'>
        <Pill onClick={onConfirm}>{confirmLabel}</Pill>
        <TextLink onClick={onClose}>{cancelLabel ?? <Trans>Cancel</Trans>}</TextLink>
      </div>
    </Dialog>
  );
}
