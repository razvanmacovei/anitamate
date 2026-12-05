import { Glyph } from '../ui/Glyph.jsx';
import { useLingui } from '@lingui/react/macro';
import { isFirmwareSupported } from './firmwareVersion.js';

// Small inline note for machines whose firmware predates what the app expects; renders nothing otherwise.
export function FirmwareWarning({ version, compact = false, className = '' }) {
  const { t } = useLingui();
  if (isFirmwareSupported(version) !== false) return null;
  const message = t`Firmware ${version} – not all features may be available.`;
  return (
    <span
      className={`text-small text-latte flex items-start gap-1.5 ${compact ? 'whitespace-nowrap' : ''} ${className}`}
      title={compact ? message : undefined}
    >
      <Glyph name='alert' size={16} className='text-honey mt-[3px] shrink-0' />
      <span>{compact ? t`Old firmware` : message}</span>
    </span>
  );
}
