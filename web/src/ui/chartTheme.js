import { Chart } from 'chart.js';
import { COLORS, FONTS } from './tokens.js';

/**
 * Chart.js defaults for the v3 look (plan 3): Nunito 400 13 in latte, no grid, a 1 px `line` axis,
 * deep tooltips with cream text (radius 12, no border), no legend boxes. Idempotent, so call it
 * again after registering more plugins (Legend, Tooltip). Called by the chart modules themselves
 * (never from the entry chunk, so Chart.js stays lazy).
 */
export function applyChartTheme(ChartClass = Chart) {
  const d = ChartClass.defaults;

  d.font.family = FONTS.sans;
  d.font.weight = 400;
  d.font.size = 13;
  d.color = COLORS.latte;
  d.borderColor = COLORS.line;

  if (d.scale?.grid) {
    d.scale.grid.display = false;
    if (d.scale.border) {
      d.scale.border.color = COLORS.line;
      d.scale.border.width = 1;
    }
    d.scale.ticks.color = COLORS.latte;
  }

  const line = d.elements?.line;
  if (line) {
    line.borderWidth = 2;
    line.borderCapStyle = 'round';
    line.borderJoinStyle = 'round';
  }
  const point = d.elements?.point;
  if (point) {
    point.radius = 0;
    point.hoverRadius = 4;
    point.backgroundColor = COLORS.ground;
  }

  // Element and plugin defaults exist only once registered; set what is there.
  const tooltip = d.plugins?.tooltip;
  if (tooltip) {
    tooltip.backgroundColor = COLORS.deep;
    tooltip.titleColor = COLORS.cream;
    tooltip.bodyColor = COLORS.cream;
    tooltip.footerColor = COLORS.latte;
    tooltip.borderWidth = 0;
    tooltip.cornerRadius = 12;
    tooltip.padding = 10;
    tooltip.caretSize = 0;
    tooltip.displayColors = false;
    tooltip.titleFont = { family: FONTS.sans, weight: 400, size: 13 };
    tooltip.bodyFont = { family: FONTS.sans, weight: 400, size: 14 };
  }

  const legend = d.plugins?.legend;
  if (legend?.labels) {
    legend.labels.color = COLORS.latte;
    legend.labels.boxWidth = 14;
    legend.labels.boxHeight = 2;
    legend.labels.font = { family: FONTS.sans, weight: 400, size: 13 };
  }
}
