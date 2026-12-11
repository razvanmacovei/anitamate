// The legacy dashboard layout preference. The web app no longer has a dashboard, but Settings
// still exports and imports the value, so settings files stay compatible both ways.
const DASHBOARD_LAYOUT_KEY = 'dashboardLayout';

export const DASHBOARD_LAYOUTS = {
  ORDER_FIRST: 'order-first',
  ORDER_LAST: 'order-last',
};

export const getDashboardLayout = () => {
  if (!globalThis.window?.localStorage) {
    return DASHBOARD_LAYOUTS.ORDER_FIRST;
  }
  try {
    return localStorage.getItem(DASHBOARD_LAYOUT_KEY) || DASHBOARD_LAYOUTS.ORDER_FIRST;
  } catch {
    return DASHBOARD_LAYOUTS.ORDER_FIRST;
  }
};

export const setDashboardLayout = layout => {
  if (layout === null || layout === undefined) return false;
  try {
    localStorage.setItem(DASHBOARD_LAYOUT_KEY, layout);
    return true;
  } catch {
    return false;
  }
};
