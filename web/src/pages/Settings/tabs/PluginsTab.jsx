import { PluginCard } from '../PluginCard.jsx';

export function PluginsTab({
  form,
  set,
  schedules,
  setSchedules,
  onSmartDoseSaved,
  onSmartDoseSaving,
  settingsDisabled,
}) {
  return (
    <PluginCard
      form={form}
      set={set}
      schedules={schedules}
      setSchedules={setSchedules}
      onSmartDoseSaved={onSmartDoseSaved}
      onSmartDoseSaving={onSmartDoseSaving}
      settingsDisabled={settingsDisabled}
    />
  );
}
