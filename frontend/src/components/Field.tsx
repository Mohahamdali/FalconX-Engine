import type { InputHTMLAttributes, ReactNode } from 'react';

interface Props extends InputHTMLAttributes<HTMLInputElement> {
  label: string;
  name: string;
  error?: string;
  hint?: string;
  optional?: boolean;
  action?: ReactNode;
  options?: { code: string; name: string }[];
}

export function Field({ label, name, error, hint, optional, action, options, ...input }: Props) {
  const note = error || hint;
  const control = {
    id: name,
    name,
    'aria-invalid': error ? true : undefined,
    'aria-describedby': note ? `${name}-note` : undefined,
    className: `h-12 w-full rounded-xl border bg-field px-4 text-base transition-colors hover:border-muted ${
      error ? 'border-down' : 'border-edge'
    } ${action ? 'pr-18' : ''}`,
  };

  return (
    <div>
      <div className="mb-2 flex justify-between text-sm">
        <label htmlFor={name} className="font-medium">
          {label}
        </label>
        {optional && <span className="text-muted">Optional</span>}
      </div>
      <div className="relative">
        {options ? (
          <select
            {...control}
            className={`${control.className} appearance-none pr-10`}
            autoComplete={input.autoComplete}
            defaultValue=""
          >
            <option value="">Choose</option>
            {options.map((option) => (
              <option key={option.code} value={option.code}>
                {option.name}
              </option>
            ))}
          </select>
        ) : (
          <input {...control} {...input} />
        )}
        {action}
        {options && (
          <svg
            viewBox="0 0 12 8"
            aria-hidden="true"
            className="pointer-events-none absolute top-1/2 right-4 w-3 -translate-y-1/2 fill-none stroke-muted stroke-2"
          >
            <path d="m1 1 5 5 5-5" />
          </svg>
        )}
      </div>
      {note && (
        <p id={`${name}-note`} className={`mt-2 text-sm ${error ? 'text-down' : 'text-muted'}`}>
          {note}
        </p>
      )}
    </div>
  );
}
