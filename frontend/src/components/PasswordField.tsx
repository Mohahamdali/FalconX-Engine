import { useState } from 'react';
import { Field } from './Field';

interface Props {
  label: string;
  autoComplete: 'current-password' | 'new-password';
  error?: string;
}

export function PasswordField({ label, autoComplete, error }: Props) {
  const [shown, setShown] = useState(false);

  return (
    <Field
      label={label}
      name="password"
      type={shown ? 'text' : 'password'}
      autoComplete={autoComplete}
      autoCapitalize="none"
      spellCheck={false}
      maxLength={128}
      hint={autoComplete === 'new-password' ? 'At least 10 characters.' : undefined}
      error={error}
      action={
        <button
          type="button"
          aria-label={shown ? 'Hide password' : 'Show password'}
          onClick={() => setShown(!shown)}
          className="absolute inset-y-0 right-0 w-16 cursor-pointer text-sm font-medium text-muted hover:text-text"
        >
          {shown ? 'Hide' : 'Show'}
        </button>
      }
    />
  );
}
