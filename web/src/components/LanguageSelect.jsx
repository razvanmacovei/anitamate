import { useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { Field, Select } from '../ui/Field.jsx';
import { AUTO_LOCALE, LOCALES, getStoredLocale, setLocale } from '../i18n.js';

// UI language, stored per browser/phone; 'Automatic' follows the system language.
export function LanguageSelect() {
  const { t } = useLingui();
  const [value, setValue] = useState(getStoredLocale);

  return (
    <Field label={t`Language`} id='ui-language'>
      <Select
        id='ui-language'
        width={200}
        value={value}
        onChange={async e => {
          setValue(e.currentTarget.value);
          await setLocale(e.currentTarget.value);
          // Messages are resolved when components render, so reload to apply everywhere.
          window.location.reload();
        }}
      >
        <option value={AUTO_LOCALE}>{t`Automatic`}</option>
        {LOCALES.map(l => (
          <option key={l.code} value={l.code}>
            {l.label}
          </option>
        ))}
      </Select>
    </Field>
  );
}
