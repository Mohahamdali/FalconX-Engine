export function Brand({ className = '' }: { className?: string }) {
  return (
    <a href="/" className={`type-display inline-flex items-center gap-2 ${className}`}>
      <svg viewBox="4 7 24 19" className="h-[0.8em] fill-up" aria-hidden="true">
        <path d="M4 7h24l-6 6H14l-3 3h8l-5 5h-4l-4 5z" />
      </svg>
      FalconX
    </a>
  );
}
