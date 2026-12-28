import { useId, type InputHTMLAttributes, type ReactNode } from 'react';

interface Props extends InputHTMLAttributes<HTMLInputElement> {
  label: string;
  error?: string;
  hint?: string;
  /** A control placed inside the field, at its right edge. */
  action?: ReactNode;
}

export function TextField({ label, error, hint, action, ...input }: Props) {
  const id = useId();
  const note = error ?? hint;
  return (
    <div>
      <label htmlFor={id} className="mb-2 block text-sm font-semibold">
        {label}
      </label>
      <div className="relative">
        <input
          id={id}
          aria-invalid={error ? true : undefined}
          aria-describedby={note ? `${id}-note` : undefined}
          className={`h-12 w-full border bg-field px-3.5 text-base transition-colors hover:border-muted ${
            error ? 'border-danger' : 'border-edge'
          } ${action ? 'pr-18' : ''}`}
          {...input}
        />
        {action}
      </div>
      {note && (
        <p id={`${id}-note`} className={`mt-2 text-sm ${error ? 'text-danger' : 'text-muted'}`}>
          {note}
        </p>
      )}
    </div>
  );
}
