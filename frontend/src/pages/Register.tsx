import { useRef, useState, type FormEvent } from 'react';
import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { ResendButton } from '../components/ResendButton';
import { register } from '../lib/api';
import { countries } from '../lib/countries';

type Errors = Record<string, string>;

function latestBirthDate() {
  const date = new Date();
  date.setUTCFullYear(date.getUTCFullYear() - 18);
  return date.toISOString().slice(0, 10);
}

function check(values: Record<string, string>) {
  const errors: Errors = {};
  if (!values.first_name?.trim()) errors.first_name = 'First name is required.';
  if (!values.last_name?.trim()) errors.last_name = 'Last name is required.';
  if (!values.email?.trim()) errors.email = 'Email is required.';
  else if (!/^\S+@\S+\.\S+$/.test(values.email.trim())) errors.email = 'Email is not valid.';
  if (!values.password) errors.password = 'Password is required.';
  else if (values.password.length < 10) errors.password = 'Use at least 10 characters.';
  if (!values.date_of_birth) errors.date_of_birth = 'Enter your full date of birth.';
  else if (values.date_of_birth > latestBirthDate())
    errors.date_of_birth = 'You must be at least 18 years old.';
  return errors;
}

export function Register() {
  const form = useRef<HTMLFormElement>(null);
  const [errors, setErrors] = useState<Errors>({});
  const [formError, setFormError] = useState('');
  const [sending, setSending] = useState(false);
  const [showPassword, setShowPassword] = useState(false);
  const [createdEmail, setCreatedEmail] = useState('');

  function showErrors(found: Errors) {
    setErrors(found);
    const fields = Array.from(form.current!.elements) as HTMLInputElement[];
    fields.find((field) => found[field.name])?.focus();
  }

  async function submit(event: FormEvent) {
    event.preventDefault();
    if (sending) return;

    const values = Object.fromEntries(new FormData(form.current!)) as Record<string, string>;
    const found = check(values);
    setFormError('');
    showErrors(found);
    if (Object.keys(found).length > 0) return;

    setSending(true);
    const result = await register(values);
    setSending(false);

    if (result.ok) setCreatedEmail(values.email!.trim());
    else if (result.field) showErrors({ [result.field]: result.message });
    else setFormError(result.message);
  }

  function clearError(event: FormEvent) {
    const { name } = event.target as HTMLInputElement;
    if (errors[name]) setErrors({ ...errors, [name]: '' });
  }

  return (
    <PageLayout>
      {createdEmail ? (
        <>
          <div role="status">
            <h1 className="type-display text-3xl">Check your email</h1>
            <p className="mt-4 text-lg break-words text-muted">
              We sent a link to {createdEmail}. Open it to confirm your account. It works for 24
              hours.
            </p>
          </div>
          <ResendButton email={createdEmail} />
        </>
      ) : (
        <>
          <h1 className="type-display text-3xl">Create your account</h1>
          <p className="mt-2 mb-7 text-muted">
            FalconX uses fake money only. Nothing to deposit.
          </p>
          <form
            ref={form}
            onSubmit={submit}
            onInput={clearError}
            noValidate
            className="space-y-4"
          >
            <div className="grid gap-4 sm:grid-cols-2">
              <Field
                label="First name"
                name="first_name"
                autoComplete="given-name"
                maxLength={100}
                error={errors.first_name}
              />
              <Field
                label="Last name"
                name="last_name"
                autoComplete="family-name"
                maxLength={100}
                error={errors.last_name}
              />
            </div>
            <Field
              label="Email"
              name="email"
              type="email"
              autoComplete="email"
              maxLength={254}
              error={errors.email}
            />
            <Field
              label="Password"
              name="password"
              type={showPassword ? 'text' : 'password'}
              autoComplete="new-password"
              autoCapitalize="none"
              spellCheck={false}
              maxLength={128}
              hint="At least 10 characters."
              error={errors.password}
              action={
                <button
                  type="button"
                  aria-label={showPassword ? 'Hide password' : 'Show password'}
                  onClick={() => setShowPassword(!showPassword)}
                  className="absolute inset-y-0 right-0 w-16 cursor-pointer text-sm font-medium text-muted hover:text-text"
                >
                  {showPassword ? 'Hide' : 'Show'}
                </button>
              }
            />
            <Field
              label="Date of birth"
              name="date_of_birth"
              type="date"
              autoComplete="bday"
              max={latestBirthDate()}
              hint="You must be at least 18."
              error={errors.date_of_birth}
            />
            <div className="grid gap-4 sm:grid-cols-2">
              <Field
                label="Phone"
                name="phone"
                type="tel"
                autoComplete="tel"
                maxLength={30}
                optional
                error={errors.phone}
              />
              <Field
                label="Country"
                name="country"
                autoComplete="country"
                options={countries}
                optional
                error={errors.country}
              />
            </div>
            <div role="alert">
              {formError && (
                <p className="rounded-xl border border-down/50 bg-down/10 px-4 py-3 text-sm text-down">
                  {formError}
                </p>
              )}
            </div>
            <button
              type="submit"
              aria-disabled={sending}
              className="h-12 w-full cursor-pointer rounded-xl bg-up font-semibold text-ink transition-colors hover:bg-up-bright aria-disabled:cursor-wait aria-disabled:opacity-70"
            >
              {sending ? 'Creating account…' : 'Create account'}
            </button>
          </form>
        </>
      )}
    </PageLayout>
  );
}
