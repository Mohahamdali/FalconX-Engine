import { useEffect, useState } from 'react';
import { Field } from '../components/Field';
import { PageLayout } from '../components/PageLayout';
import { ResendButton } from '../components/ResendButton';
import { verifyEmail, type Result } from '../lib/api';
import { tokenFromUrl } from '../lib/page';

export function VerifyEmail() {
  const [result, setResult] = useState<Result | null>(null);
  const [email, setEmail] = useState('');

  useEffect(() => {
    verifyEmail(tokenFromUrl()).then(setResult);
  }, []);

  return (
    <PageLayout>
      {!result && <h1 className="type-display text-3xl">Confirming your email…</h1>}

      {result?.ok && (
        <div role="status">
          <h1 className="type-display text-3xl">Your email is confirmed.</h1>
          <p className="mt-4 mb-7 text-lg text-muted">Your account is ready.</p>
          <a href="/login" className="btn-primary w-full">
            Log in
          </a>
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
