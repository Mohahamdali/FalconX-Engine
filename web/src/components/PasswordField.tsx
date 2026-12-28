import { useState, type ComponentProps } from 'react';
import { TextField } from './TextField';

export function PasswordField(props: Omit<ComponentProps<typeof TextField>, 'type' | 'action'>) {
  const [visible, setVisible] = useState(false);
  return (
    <TextField
      {...props}
      type={visible ? 'text' : 'password'}
      action={
        <button
          type="button"
          onClick={() => setVisible(!visible)}
          aria-label={visible ? 'Hide password' : 'Show password'}
          className="absolute inset-y-0 right-0 w-16 cursor-pointer text-sm font-semibold text-muted hover:text-text"
        >
          {visible ? 'Hide' : 'Show'}
        </button>
      }
    />
  );
}
