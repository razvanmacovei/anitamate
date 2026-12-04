/**
 * AnitaMate logo: a cream coffee bean on rust, inside a black ring with pressure arcs. The name is kept
 * from upstream (GaggiMate) so the components that import it stay unchanged.
 *
 * @param {object} props
 * @param {string | number} [props.width]
 * @param {string | number} [props.height]
 */
export function GmLogoIcon({ width, height }) {
  return (
    <svg
      viewBox='0 0 152 152'
      width={width}
      height={height}
      style={{ display: 'block', flexShrink: 0 }}
      aria-hidden='true'
    >
      <circle cx='76' cy='76' r='76' fill='#121010' />
      <circle cx='76' cy='76' r='66' fill='#8E3E1E' />
      <g transform='translate(76 76) rotate(25)'>
        <ellipse rx='28' ry='42' fill='#F3E6D6' />
        <path
          d='M-6 -38 q21 38 -2 76'
          fill='none'
          stroke='#8E3E1E'
          stroke-width='5'
          stroke-linecap='round'
        />
      </g>
      <path
        d='M24 98 A57 57 0 0 1 48 26'
        fill='none'
        stroke='#F3E6D6'
        stroke-opacity='0.75'
        stroke-width='3.5'
        stroke-linecap='round'
      />
      <path
        d='M128 54 A57 57 0 0 1 104 126'
        fill='none'
        stroke='#F3E6D6'
        stroke-opacity='0.75'
        stroke-width='3.5'
        stroke-linecap='round'
      />
    </svg>
  );
}
