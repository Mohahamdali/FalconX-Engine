import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { SubmitButton } from '../components/SubmitButton';
import { forgotPassword, type Values } from '../lib/api';
import { checkEmail, onlyErrors } from '../lib/checks';
import { useForm } from '../lib/useForm';

const check = (values: Values) => onlyErrors({ email: checkEmail(values.email) });

export function ForgotPassword() {
  const form = useForm(check, forgotPassword);

  if (form.result?.ok) {
    return (
      <PageLayout>
        <div role="status">
          <h1 className="type-display text-3xl">Check your email</h1>
          <p className="mt-4 text-lg break-words text-muted">
            If {form.values.email!.trim()} has an account, we sent it a link to choose a new
            password. The link works for 1 hour.
          </p>
        </div>
      </PageLayout>
    );
  }

  return (
    <PageLayout>
      <h1 className="type-display text-3xl">Forgot your password?</h1>
      <p className="mt-2 mb-7 text-muted">We will email you a link to choose a new one.</p>
      <form {...form.props}>
        <Field
          label="Email"
          name="email"
          type="email"
          autoComplete="email"
          maxLength={254}
          error={form.errors.email}
        />
        <SubmitButton
          label="Send the link"
          sendingLabel="Sending…"
          sending={form.sending}
          error={form.formError}
        />
      </form>
      <p className="mt-6 text-center text-sm">
        <a href="/login" className="link">
          Back to log in
        </a>
      </p>
    </PageLayout>
  );
}
