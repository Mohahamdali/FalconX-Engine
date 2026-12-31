import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { PasswordField } from '../components/PasswordField';
import { ResendButton } from '../components/ResendButton';
import { SubmitButton } from '../components/SubmitButton';
import { login, type Values } from '../lib/api';
import { checkEmail, onlyErrors } from '../lib/checks';
import { goHome } from '../lib/page';
import { useForm } from '../lib/useForm';

const check = (values: Values) =>
  onlyErrors({
    email: checkEmail(values.email),
    password: values.password ? '' : 'Password is required.',
  });

async function loginAndGoHome(values: Values) {
  const result = await login(values);
  if (result.ok) goHome();
  return result;
}

export function Login() {
  const form = useForm(check, loginAndGoHome);
  const mustConfirm = form.result?.ok === false && form.result.status === 403;

  return (
    <PageLayout>
      <h1 className="type-display mb-7 text-3xl">Log in</h1>
      <form {...form.props}>
        <Field
          label="Email"
          name="email"
          type="email"
          autoComplete="email"
          maxLength={254}
          error={form.errors.email}
        />
        <PasswordField
          label="Password"
          autoComplete="current-password"
          error={form.errors.password}
        />
        <p className="text-right text-sm">
          <a href="/forgot-password" className="link">
            Forgot your password?
          </a>
        </p>
        <SubmitButton
          label="Log in"
          sendingLabel="Logging in…"
          sending={form.sending}
          error={form.formError}
        />
      </form>
      {mustConfirm && <ResendButton email={form.values.email!} />}
      <p className="mt-6 text-center text-sm text-muted">
        New here?{' '}
        <a href="/register" className="link">
          Create an account
        </a>
      </p>
    </PageLayout>
  );
}
