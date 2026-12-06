/** A quiet group label on the shot pages: latte, Nunito 400, sentence case (plan 7.3). */
export function CardTitle({ children, className = '' }) {
  return (
    <h3 className={`text-small text-latte font-sans font-normal ${className}`.trim()}>
      {children}
    </h3>
  );
}
