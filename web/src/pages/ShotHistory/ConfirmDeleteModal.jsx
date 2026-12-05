import { useLingui } from '@lingui/react/macro';
import { Dialog } from '../../ui/Dialog.jsx';
import { Pill, TextLink } from '../../ui/Controls.jsx';
import { Ruler } from '../../ui/Ruler.jsx';

/**
 * Delete confirmation on opaque paper (spec 5.3, 5.5): a headline with a verb, one sentence, the
 * destructive pill and a "Cancel" link. While a bulk delete runs it shows the progress as a ruler
 * and offers "Cancel deletion" instead.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {string} props.title
 * @param {preact.ComponentChildren} props.description
 * @param {string} props.confirmLabel
 * @param {string} [props.busyLabel]
 * @param {boolean} [props.busy]
 * @param {{current: number, total: number}|null} [props.progress]
 * @param {() => void} props.onClose
 * @param {() => void} props.onConfirm
 * @param {() => void} [props.onCancelBusy]
 */
export default function ConfirmDeleteModal({
  open,
  title,
  description,
  confirmLabel,
  busyLabel,
  busy = false,
  progress = null,
  onClose,
  onConfirm,
  onCancelBusy,
}) {
  const { t } = useLingui();
  const close = () => {
    if (!busy) onClose();
  };
  const fraction = progress?.total > 0 ? progress.current / progress.total : 0;

  return (
    <Dialog open={open} onClose={close} dismissible={!busy} title={title}>
      <p className='text-body text-roast mt-3'>{description}</p>
      {busy && progress && (
        <div className='mt-6'>
          <p className='text-caption text-roast'>
            {progress.total > 0
              ? t`Deleting shot ${progress.current} of ${progress.total}`
              : t`Preparing deletion`}
          </p>
          <Ruler
            value={fraction}
            width={260}
            ticks={[]}
            target={false}
            className='mt-2'
            ariaLabel={t`Deletion progress`}
          />
        </div>
      )}
      <div className='mt-8 flex flex-wrap items-center gap-6'>
        {busy && onCancelBusy ? (
          <TextLink onClick={onCancelBusy}>{t`Cancel deletion`}</TextLink>
        ) : (
          <>
            <Pill onClick={onConfirm} disabled={busy}>
              {busy ? (busyLabel ?? t`Deleting`) : confirmLabel}
            </Pill>
            <TextLink onClick={close} disabled={busy}>
              {t`Cancel`}
            </TextLink>
          </>
        )}
      </div>
    </Dialog>
  );
}
