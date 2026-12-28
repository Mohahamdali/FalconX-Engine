import type { Credentials } from './api';

export type FieldErrors = Partial<Record<keyof Credentials, string>>;

export const MIN_PASSWORD_LENGTH = 12;

function emailError(email: string) {
  if (!email.trim()) return 'Enter your email address.';
  if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email.trim())) return 'Enter a valid email address.';
}

const compact = (errors: { [K in keyof Credentials]: string | undefined }): FieldErrors =>
  Object.fromEntries(Object.entries(errors).filter(([, message]) => message));

export const validateLogin = ({ email, password }: Credentials) =>
  compact({ email: emailError(email), password: password ? undefined : 'Enter your password.' });

export const validateRegister = ({ email, password }: Credentials) =>
  compact({
    email: emailError(email),
    password:
      password.length < MIN_PASSWORD_LENGTH
        ? `Use at least ${MIN_PASSWORD_LENGTH} characters.`
        : undefined,
  });
