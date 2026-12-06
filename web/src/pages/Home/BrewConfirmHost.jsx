import { useContext, useEffect, useState } from 'preact/hooks';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { activeWarnings, parseWarningStates } from '../../utils/warnings.js';
import { BrewConfirmModal } from './BrewConfirmModal.jsx';

// Shows the brew confirmation whenever the controller asks for it, whichever UI or button started the brew.
// It closes when any UI answers: a cancel event, or the brew actually starting.
export function BrewConfirmHost() {
  const apiService = useContext(ApiServiceContext);
  const [open, setOpen] = useState(false);
  // Kept after closing so the dialog still has its sentences while it fades out.
  const [warnings, setWarnings] = useState([]);
  const processActive = !!machine.value.status.process?.a;

  useEffect(() => {
    const confirmId = apiService.on('evt:brew:confirm', m => {
      setWarnings(activeWarnings(parseWarningStates(m.warn)));
      setOpen(true);
    });
    const cancelId = apiService.on('evt:brew:confirm:cancel', () => setOpen(false));
    return () => {
      apiService.off('evt:brew:confirm', confirmId);
      apiService.off('evt:brew:confirm:cancel', cancelId);
    };
  }, [apiService]);

  useEffect(() => {
    if (processActive) setOpen(false);
  }, [processActive]);

  return (
    <BrewConfirmModal
      open={open}
      warnings={warnings}
      onBack={() => {
        setOpen(false);
        apiService.send({ tp: 'req:brew:confirm:cancel' });
      }}
      onIgnore={() => {
        setOpen(false);
        apiService.send({ tp: 'req:process:activate', ignoreWarnings: true });
      }}
    />
  );
}
