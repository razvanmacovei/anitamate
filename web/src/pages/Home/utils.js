import { msg } from '@lingui/core/macro';
import { i18n } from '../../i18n.js';

// The machine's modes (GaggiMate ids). `glyph` is the menu's hairline glyph; `label` is a getter
// so it reads in the active locale.
export const MODES = [
  { id: 0, glyph: 'power', labelMsg: msg({ message: 'Standby', context: 'machine mode' }) },
  { id: 1, glyph: 'cupTop', labelMsg: msg({ message: 'Brew', context: 'machine mode' }) },
  { id: 2, glyph: 'jug', labelMsg: msg({ message: 'Steam', context: 'machine mode' }) },
  { id: 3, glyph: 'water', labelMsg: msg({ message: 'Water', context: 'machine mode' }) },
  { id: 4, glyph: 'grind', labelMsg: msg({ message: 'Grind', context: 'machine mode' }) },
].map(m => ({
  ...m,
  get label() {
    return i18n._(m.labelMsg);
  },
}));

export const modeLabel = id => MODES.find(m => m.id === id)?.label ?? '';

/** "0:12" for the water screen. */
export const fmtElapsed = (ms = 0) => {
  const secs = Math.max(0, Math.floor(ms / 1000));
  return `${Math.floor(secs / 60)}:${String(secs % 60).padStart(2, '0')}`;
};
