/**
 * AnitaMate logo: a coffee bean inside a pressure ring. The name is kept from upstream (GaggiMate)
 * so the components that import it stay unchanged.
 *
 * @param {object} props
 * @param {string | number} [props.width]
 * @param {string | number} [props.height]
 */
export function GmLogoIcon({ width, height }) {
  return (
    <svg
      viewBox='0 0 144 144'
      width={width}
      height={height}
      style={{ display: 'block', flexShrink: 0 }}
      aria-hidden='true'
    >
      <circle cx='72' cy='72' r='72' fill='#2B1A12' />
      <g transform='translate(72 72) rotate(25)'>
        <ellipse rx='30' ry='44' fill='#C8883A' />
        <path
          d='M-6 -40 q22 40 -2 80'
          fill='none'
          stroke='#2B1A12'
          stroke-width='5'
          stroke-linecap='round'
        />
      </g>
      <path
        d='M16 94 A60 60 0 0 1 42 20'
        fill='none'
        stroke='#F3E3C7'
        stroke-width='4'
        stroke-linecap='round'
      />
      <path
        d='M128 50 A60 60 0 0 1 102 124'
        fill='none'
        stroke='#F3E3C7'
        stroke-width='4'
        stroke-linecap='round'
      />
    </svg>
  );
}
