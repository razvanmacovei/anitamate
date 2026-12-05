// AnitaMate "Manometer" primitives. See README.md in this folder.
export { COLORS, SERIES, STROKES, FONTS, MOTION, prefersReducedMotion } from './tokens.js';
export { Glyph, GLYPH_NAMES } from './Glyph.jsx';
export { SideArc, sideArcBox, sideArcTop, arcScaleFor } from './SideArc.jsx';
export { Instrument } from './Instrument.jsx';
export { Numeral, Pair, formatFigure } from './Numeral.jsx';
export { ActionCircle, Pill, TextLink } from './Controls.jsx';
export { Tabs, Choice } from './Tabs.jsx';
export { ListRow, Sparkline } from './ListRow.jsx';
export { Ruler } from './Ruler.jsx';
export { Field, Input, Select, TextArea, Toggle, Stepper } from './Field.jsx';
export { Dialog, Sheet } from './Dialog.jsx';
export { Popover } from './Popover.jsx';
export { EmptyState, ErrorState, Loading, InlineNotice } from './States.jsx';
export { PageTitle } from './PageTitle.jsx';
export { useMediaQuery, useIsDesktop, useReducedMotion, DESKTOP_QUERY } from './useMediaQuery.js';
// Chart.js is heavy: import RecorderChart / RecorderLegend from './RecorderChart.jsx' directly
// inside lazily loaded pages, never through this barrel.
