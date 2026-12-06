import { useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { Dialog } from '../../ui/Dialog.jsx';
import { Field, Input, Toggle } from '../../ui/Field.jsx';
import { Pill, TextLink } from '../../ui/Controls.jsx';
import { InlineNotice } from '../../ui/States.jsx';

/**
 * Upload one shot to visualizer.coffee. Same behaviour as the old modal: username and password,
 * optional "remember" in localStorage, the parent does the upload and throws on failure.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose
 * @param {(username: string, password: string) => Promise<void>} props.onUpload
 * @param {boolean} [props.uploading]
 * @param {preact.ComponentChildren} [props.shotLabel] what is being uploaded, one line
 */
export function VisualizerUploadDialog({ open, onClose, onUpload, uploading = false, shotLabel }) {
  const { t } = useLingui();
  const [username, setUsername] = useState('');
  const [password, setPassword] = useState('');
  const [showPassword, setShowPassword] = useState(false);
  const [remember, setRemember] = useState(false);
  const [error, setError] = useState('');

  useEffect(() => {
    if (!open) return;
    setError('');
    const savedRemember = localStorage.getItem('visualizer_remember') === 'true';
    const savedUsername = localStorage.getItem('visualizer_username');
    if (savedRemember && savedUsername) {
      setUsername(savedUsername);
      setRemember(true);
      const savedPassword = localStorage.getItem('visualizer_password');
      if (savedPassword) setPassword(savedPassword);
    }
  }, [open]);

  const close = () => {
    if (uploading) return;
    setUsername('');
    setPassword('');
    onClose();
  };

  const submit = async event => {
    event.preventDefault();
    if (!username.trim() || !password.trim()) {
      setError(t`Please enter both username and password`);
      return;
    }
    setError('');
    try {
      await onUpload(username.trim(), password);
      if (remember) {
        localStorage.setItem('visualizer_username', username.trim());
        localStorage.setItem('visualizer_password', password);
        localStorage.setItem('visualizer_remember', 'true');
      } else {
        localStorage.removeItem('visualizer_username');
        localStorage.removeItem('visualizer_password');
        localStorage.removeItem('visualizer_remember');
      }
      setUsername('');
      setPassword('');
      onClose();
    } catch (e) {
      const message = e?.message || '';
      setError(t`The upload failed: ${message}`);
    }
  };

  return (
    <Dialog
      open={open}
      onClose={close}
      dismissible={!uploading}
      title={t`Upload to Visualizer.coffee`}
    >
      {shotLabel && <p className='text-body text-latte mt-2 text-center'>{shotLabel}</p>}
      <form onSubmit={submit} name='visualizer-login' method='post' className='mt-6'>
        <Field label={t`Username`} layout='stack'>
          {id => (
            <Input
              id={id}
              name='username'
              type='text'
              autoComplete='username'
              value={username}
              disabled={uploading}
              onInput={e => setUsername(e.currentTarget.value)}
              width='100%'
            />
          )}
        </Field>
        <Field label={t`Password`} layout='stack'>
          {id => (
            <div className='flex w-full items-center gap-4'>
              <Input
                id={id}
                name='password'
                type={showPassword ? 'text' : 'password'}
                autoComplete='current-password'
                value={password}
                disabled={uploading}
                onInput={e => setPassword(e.currentTarget.value)}
                className='min-w-0 flex-1'
              />
              <TextLink
                onClick={() => setShowPassword(v => !v)}
                disabled={uploading}
                aria-pressed={showPassword ? 'true' : 'false'}
              >
                {showPassword ? t`Hide` : t`Show`}
              </TextLink>
            </div>
          )}
        </Field>
        <Field
          label={t`Remember credentials`}
          help={t`Stored in this browser only, and only when this is on.`}
        >
          {id => <Toggle id={id} checked={remember} onChange={setRemember} disabled={uploading} />}
        </Field>
        {error && (
          <InlineNotice tone='error' className='mt-4'>
            {error}
          </InlineNotice>
        )}
        <div className='am-dialog__actions'>
          <Pill type='submit' disabled={uploading || !username.trim() || !password.trim()}>
            {uploading ? t`Uploading` : t`Upload shot`}
          </Pill>
          <TextLink onClick={close} disabled={uploading}>
            <Trans>Cancel</Trans>
          </TextLink>
        </div>
      </form>
    </Dialog>
  );
}
