import { Chart } from 'chart.js';
import { COLORS, FONTS } from './tokens.js';

/**
 * Chart.js defaults for the "Manometer" look (spec 5.8 step 4): Nunito 600 12 in roast, no grid,
 * grad axis lines, porcelain tooltips with ink text, no legend boxes. Idempotent, so call it again
 * after registering more plugins (Legend, Tooltip). Called by the
 * chart modules themselves (never from the entry chunk, so Chart.js stays lazy).
 */
export function applyChartTheme(ChartClass = Chart) {
  const d = ChartClass.defaults;

  d.font.family = FONTS.sans;
  d.font.weight = 600;
  d.font.size = 12;
  d.color = COLORS.roast;
  d.borderColor = COLORS.grad;

  if (d.scale?.grid) {
    d.scale.grid.display = false;
    if (d.scale.border) {
      d.scale.border.color = COLORS.grad;
      d.scale.border.width = 1.5;
    }
    d.scale.ticks.color = COLORS.roast;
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
    point.backgroundColor = COLORS.paper;
  }

  // Element and plugin defaults exist only once registered; set what is there.
  const tooltip = d.plugins?.tooltip;
  if (tooltip) {
    tooltip.backgroundColor = COLORS.porcelain;
    tooltip.titleColor = COLORS.ink;
    tooltip.bodyColor = COLORS.ink;
    tooltip.footerColor = COLORS.roast;
    tooltip.borderWidth = 0;
    tooltip.cornerRadius = 8;
    tooltip.padding = 10;
    tooltip.caretSize = 0;
    tooltip.displayColors = false;
    tooltip.titleFont = { family: FONTS.sans, weight: 600, size: 12 };
    tooltip.bodyFont = { family: FONTS.sans, weight: 500, size: 13 };
  }

  const legend = d.plugins?.legend;
  if (legend?.labels) {
    legend.labels.color = COLORS.roast;
    legend.labels.boxWidth = 14;
    legend.labels.boxHeight = 2;
    legend.labels.font = { family: FONTS.sans, weight: 600, size: 12 };
  }
}
