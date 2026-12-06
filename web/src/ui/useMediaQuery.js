import { useEffect, useState } from 'preact/hooks';

/** Live boolean for a CSS media query. */
export function useMediaQuery(query) {
  const get = () =>
    typeof window !== 'undefined' && window.matchMedia ? window.matchMedia(query).matches : false;
  const [matches, setMatches] = useState(get);
  useEffect(() => {
    const mql = window.matchMedia(query);
    const onChange = () => setMatches(mql.matches);
    onChange();
    mql.addEventListener('change', onChange);
    return () => mql.removeEventListener('change', onChange);
  }, [query]);
  return matches;
}

/** The spec's desktop layout: min-width 900 (Tailwind `desk:`). */
export const DESKTOP_QUERY = '(min-width: 900px)';

export function useIsDesktop() {
  return useMediaQuery(DESKTOP_QUERY);
}

export function useReducedMotion() {
  return useMediaQuery('(prefers-reduced-motion: reduce)');
}

/** Phones: under 600 px (the bottom band, the phone type sizes). */
export const PHONE_QUERY = '(max-width: 599px)';

export function useIsPhone() {
  return useMediaQuery(PHONE_QUERY);
}
