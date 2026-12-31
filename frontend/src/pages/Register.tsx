import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { PasswordField } from '../components/PasswordField';
import { ResendButton } from '../components/ResendButton';
import { SubmitButton } from '../components/SubmitButton';
import { register, type Values } from '../lib/api';
import { checkEmail, checkNewPassword, onlyErrors } from '../lib/checks';
import { countries } from '../lib/countries';
import { useForm } from '../lib/useForm';

function latestBirthDate() {
  const date = new Date();
  date.setUTCFullYear(date.getUTCFullYear() - 18);
  return date.toISOString().slice(0, 10);
}

function checkBirthDate(date = '') {
  if (!date) return 'Enter your full date of birth.';
  if (date > latestBirthDate()) return 'You must be at least 18 years old.';
  return '';
}

const check = (values: Values) =>
  onlyErrors({
    first_name: values.first_name?.trim() ? '' : 'First name is required.',
    last_name: values.last_name?.trim() ? '' : 'Last name is required.',
    email: checkEmail(values.email),
    password: checkNewPassword(values.password),
    date_of_birth: checkBirthDate(values.date_of_birth),
  });

export function Register() {
  const form = useForm(check, register);
  const { errors } = form;

  if (form.result?.ok) {
    const email = form.values.email!.trim();
    return (
      <PageLayout>
        <div role="status">
          <h1 className="type-display text-3xl">Check your email</h1>
          <p className="mt-4 text-lg break-words text-muted">
            We sent a link to {email}. Open it to confirm your account. It works for 24 hours.
          </p>
        </div>
        <ResendButton email={email} />
      </PageLayout>
    );
  }

  return (
    <PageLayout>
      <h1 className="type-display text-3xl">Create your account</h1>
      <p className="mt-2 mb-7 text-muted">FalconX uses fake money only. Nothing to deposit.</p>
      <form {...form.props}>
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
        <PasswordField label="Password" autoComplete="new-password" error={errors.password} />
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
        <SubmitButton
          label="Create account"
          sendingLabel="Creating account…"
          sending={form.sending}
          error={form.formError}
        />
      </form>
      <p className="mt-6 text-center text-sm text-muted">
        Already have an account?{' '}
        <a href="/login" className="link">
          Log in
        </a>
      </p>
    </PageLayout>
  );
}
