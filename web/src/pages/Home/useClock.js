import { useEffect, useState } from 'preact/hooks';
import { clock24hSignal } from '../../utils/dashboardManager.js';

/**
 * The browser's time as on the panel, updated once a minute (on the minute, nothing in between):
 * { time: '7:42', period: 'PM', now } with the 12-hour setting (period null on the 24-hour clock),
 * so the period can be drawn as a small unit after the digits; `now` is the Date of that minute.
 */
export function useClock() {
  const [now, setNow] = useState(() => new Date());
  useEffect(() => {
    let timer;
    const schedule = () => {
      const ms = 60000 - (Date.now() % 60000) + 50;
      timer = setTimeout(() => {
        setNow(new Date());
        schedule();
      }, ms);
    };
    schedule();
    return () => clearTimeout(timer);
  }, []);
  const hour12 = !clock24hSignal.value;
  const h = now.getHours();
  const m = String(now.getMinutes()).padStart(2, '0');
  if (!hour12) return { time: `${h}:${m}`, period: null, now };
  return { time: `${h % 12 || 12}:${m}`, period: h < 12 ? 'AM' : 'PM', now };
}
