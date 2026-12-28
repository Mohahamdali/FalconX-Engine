import { useMutation } from '@tanstack/react-query';
import { useRef, useState, type FormEvent, type ReactNode } from 'react';
import { ApiError, type Credentials } from '../lib/api';
import type { FieldErrors } from '../lib/validation';
import { Brand } from './Brand';
import { PasswordField } from './PasswordField';
import { TextField } from './TextField';

interface Props {
  title: string;
  submitLabel: string;
  pendingLabel: string;
  passwordAutoComplete: 'current-password' | 'new-password';
  passwordHint?: string;
  validate: (credentials: Credentials) => FieldErrors;
  submit: (credentials: Credentials) => Promise<void>;
  footer: ReactNode;
}

export function AuthForm(props: Props) {
  const form = useRef<HTMLFormElement>(null);
  const [values, setValues] = useState<Credentials>({ email: '', password: '' });
  const [errors, setErrors] = useState<FieldErrors>({});

  function showErrors(next: FieldErrors) {
    setErrors(next);
    const first = next.email ? 'email' : next.password ? 'password' : null;
    if (first) form.current?.querySelector<HTMLInputElement>(`[name=${first}]`)?.focus();
  }

  const mutation = useMutation({
    mutationFn: props.submit,
    onError: (error) => {
      if (error instanceof ApiError) showErrors(error.fields);
    },
  });

  function handleSubmit(event: FormEvent) {
    event.preventDefault();
    if (mutation.isPending) return;
    mutation.reset();
    const found = props.validate(values);
    showErrors(found);
    if (Object.keys(found).length === 0) mutation.mutate(values);
  }

  const change = (field: keyof Credentials) => (event: { target: { value: string } }) => {
    setValues({ ...values, [field]: event.target.value });
    setErrors({ ...errors, [field]: undefined });
  };

  const { error } = mutation;
  const hasFieldErrors = error instanceof ApiError && Object.keys(error.fields).length > 0;
  const formError = error && !hasFieldErrors ? error.message : null;

  return (
    <div className="grid min-h-dvh lg:grid-cols-[1.15fr_1fr]">
      <aside className="relative hidden overflow-hidden border-r border-line lg:block">
        <div className="chart-grid absolute inset-0 [mask-image:linear-gradient(to_top_right,black,transparent_75%)]" />
        <div className="relative flex h-full flex-col justify-between p-12">
          <Brand className="text-xl" />
          <div className="animate-rise">
            <p className="type-display max-w-[12ch] text-6xl leading-[0.95] xl:text-7xl">
              Practice the market.
            </p>
            <p className="mt-6 max-w-sm text-lg text-muted">
              Paper trading only. No real money goes in or out.
            </p>
          </div>
        </div>
      </aside>

      <main className="flex flex-col px-5 py-8 sm:px-12 lg:justify-center">
        <Brand className="mb-14 text-xl lg:hidden" />
        <div className="mx-auto w-full max-w-sm animate-rise">
          <h1 className="type-display mb-8 text-3xl">{props.title}</h1>
          <form ref={form} onSubmit={handleSubmit} noValidate className="space-y-5">
            <TextField
              label="Email"
              name="email"
              type="email"
              autoComplete="email"
              autoCapitalize="none"
              spellCheck={false}
              value={values.email}
              onChange={change('email')}
              error={errors.email}
            />
            <PasswordField
              label="Password"
              name="password"
              autoComplete={props.passwordAutoComplete}
              maxLength={128}
              value={values.password}
              onChange={change('password')}
              error={errors.password}
              hint={props.passwordHint}
            />
            <div role="alert">
              {formError && (
                <p className="border border-danger/50 bg-danger/10 px-3.5 py-3 text-sm text-danger">
                  {formError}
                </p>
              )}
            </div>
            <button
              type="submit"
              aria-disabled={mutation.isPending}
              className="h-12 w-full cursor-pointer bg-amber font-bold text-ink transition-colors hover:bg-amber-bright aria-disabled:cursor-wait aria-disabled:opacity-70"
            >
              {mutation.isPending ? props.pendingLabel : props.submitLabel}
            </button>
          </form>
          <p className="mt-8 text-sm text-muted">{props.footer}</p>
        </div>
      </main>
    </div>
  );
}

export const footerLink =
  'font-semibold text-amber underline underline-offset-4 hover:text-amber-bright';
