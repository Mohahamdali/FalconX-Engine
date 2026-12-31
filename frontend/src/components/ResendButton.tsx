import { useState } from 'react';
import { resendVerification } from '../lib/api';

export function ResendButton({ email }: { email: string }) {
  const [sending, setSending] = useState(false);
  const [message, setMessage] = useState('');

  async function resend() {
    if (sending) return;
    setSending(true);
    const result = await resendVerification(email);
    setSending(false);
    setMessage(
      result.ok ? 'If this account still needs it, a new link is on its way.' : result.message,
    );
  }

  return (
    <>
      <button
        type="button"
        onClick={resend}
        aria-disabled={sending}
        className="mt-6 h-12 w-full cursor-pointer rounded-xl border border-edge font-semibold transition-colors hover:border-up aria-disabled:cursor-wait aria-disabled:opacity-70"
      >
        {sending ? 'Sending…' : 'Send a new link'}
      </button>
      <p role="status" className="mt-3 text-sm text-muted">
        {message}
      </p>
    </>
  );
}
