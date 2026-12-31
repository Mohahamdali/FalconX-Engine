import { PageLayout } from '../components/PageLayout';
import { PasswordField } from '../components/PasswordField';
import { SubmitButton } from '../components/SubmitButton';
import { resetPassword, type Values } from '../lib/api';
import { checkNewPassword, onlyErrors } from '../lib/checks';
import { tokenFromUrl } from '../lib/page';
import { useForm } from '../lib/useForm';

const check = (values: Values) => onlyErrors({ password: checkNewPassword(values.password) });

const send = (values: Values) => resetPassword({ ...values, token: tokenFromUrl() });

export function ResetPassword() {
  const form = useForm(check, send);

  if (form.result?.ok) {
    return (
      <PageLayout>
        <div role="status">
          <h1 className="type-display text-3xl">Your password is changed.</h1>
          <p className="mt-4 mb-7 text-lg text-muted">You are logged out on every device.</p>
        </div>
        <a href="/login" className="btn-primary w-full">
          Log in
        </a>
      </PageLayout>
    );
  }

  return (
    <PageLayout>
      <h1 className="type-display mb-7 text-3xl">Choose a new password</h1>
      <form {...form.props}>
        <PasswordField
          label="New password"
          autoComplete="new-password"
          error={form.errors.password}
        />
        <SubmitButton
          label="Save password"
          sendingLabel="Saving…"
          sending={form.sending}
          error={form.formError}
        />
      </form>
      <p className="mt-6 text-center text-sm">
        <a href="/forgot-password" className="link">
          Get a new link
        </a>
      </p>
    </PageLayout>
  );
}
