import { Link } from 'react-router';
import { AuthForm, footerLink } from '../components/AuthForm';
import { register } from '../lib/api';
import { MIN_PASSWORD_LENGTH, validateRegister } from '../lib/validation';

export function RegisterPage() {
  return (
    <AuthForm
      key="register"
      title="Create an account"
      submitLabel="Create account"
      pendingLabel="Creating account…"
      passwordAutoComplete="new-password"
      passwordHint={`At least ${MIN_PASSWORD_LENGTH} characters.`}
      validate={validateRegister}
      submit={register}
      footer={
        <>
          Already have an account?{' '}
          <Link to="/login" className={footerLink}>
            Log in
          </Link>
        </>
      }
    />
  );
}
