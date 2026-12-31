import { useEffect, useState } from 'react';
import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { ResendButton } from '../components/ResendButton';
import { verifyEmail, type Result } from '../lib/api';

export function VerifyEmail() {
  const [result, setResult] = useState<Result | null>(null);
  const [email, setEmail] = useState('');

  useEffect(() => {
    const token = new URLSearchParams(window.location.search).get('token') ?? '';
    verifyEmail(token).then(setResult);
  }, []);

  return (
    <PageLayout>
      {!result && <h1 className="type-display text-3xl">Confirming your email…</h1>}

      {result?.ok && (
        <div role="status">
          <h1 className="type-display text-3xl">Your email is confirmed.</h1>
          <p className="mt-4 text-lg text-muted">
            You can log in when the login page is ready.
          </p>
        </div>
      )}

      {result && !result.ok && (
        <>
          <h1 className="type-display text-3xl">We couldn't confirm your email</h1>
          <p role="alert" className="mt-4 mb-7 text-lg text-muted">
            {result.message}
          </p>
          <Field
            label="Email"
            name="email"
            type="email"
            autoComplete="email"
            value={email}
            onChange={(event) => setEmail(event.target.value)}
          />
          <ResendButton email={email} />
        </>
      )}
    </PageLayout>
  );
}
