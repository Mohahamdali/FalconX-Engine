export type Result = { ok: true } | { ok: false; field: string | null; message: string };

async function post(path: string, values: Record<string, string>): Promise<Result> {
  try {
    const response = await fetch(`/api/accounts/${path}`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(values),
    });
    if (response.ok) return { ok: true };
    if (response.status === 429) {
      return { ok: false, field: null, message: 'Too many tries. Wait a minute and try again.' };
    }
    const data = await response.json().catch(() => null);
    return {
      ok: false,
      field: data?.field ?? null,
      message: data?.error ?? 'Something went wrong on our side. Try again soon.',
    };
  } catch {
    return {
      ok: false,
      field: null,
      message: "Can't reach the server. Check your connection and try again.",
    };
  }
}

export const register = (values: Record<string, string>) => post('register/', values);
export const verifyEmail = (token: string) => post('verify-email/', { token });
export const resendVerification = (email: string) => post('resend-verification/', { email });
