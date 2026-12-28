import { Link } from 'react-router';
import { AuthForm, footerLink } from '../components/AuthForm';
import { login } from '../lib/api';
import { validateLogin } from '../lib/validation';

export function LoginPage() {
  return (
    <AuthForm
      key="login"
      title="Log in"
      submitLabel="Log in"
      pendingLabel="Logging in…"
      passwordAutoComplete="current-password"
      validate={validateLogin}
      submit={login}
      footer={
        <>
          New here?{' '}
          <Link to="/register" className={footerLink}>
            Create an account
          </Link>
        </>
      }
    />
  );
}
