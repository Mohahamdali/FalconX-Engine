export type Result =
  | { ok: true }
  | { ok: false; status: number; field: string | null; message: string };

export type Values = Record<string, string>;

export interface User {
  id: number;
  email: string;
  first_name: string;
  last_name: string;
}

function csrfToken() {
  return document.cookie.match(/(?:^|; )csrftoken=([^;]+)/)?.[1] ?? '';
}

async function post(path: string, values: Values = {}): Promise<Result> {
  try {
    const response = await fetch(`/api/accounts/${path}`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', 'X-CSRFToken': csrfToken() },
      body: JSON.stringify(values),
    });
    const { ok, status } = response;
    if (ok) return { ok };
    if (status === 429) {
      return { ok, status, field: null, message: 'Too many tries. Wait a minute and try again.' };
    }
    const data = await response.json().catch(() => null);
    return {
      ok,
      status,
      field: data?.field ?? null,
      message: data?.error ?? 'Something went wrong on our side. Try again soon.',
    };
  } catch {
    return {
      ok: false,
      status: 0,
      field: null,
      message: "Can't reach the server. Check your connection and try again.",
    };
  }
}

export const register = (values: Values) => post('register/', values);
export const login = (values: Values) => post('login/', values);
export const logout = () => post('logout/');
export const verifyEmail = (token: string) => post('verify-email/', { token });
export const resendVerification = (email: string) => post('resend-verification/', { email });
export const forgotPassword = (values: Values) => post('forgot-password/', values);
export const resetPassword = (values: Values) => post('reset-password/', values);

export async function getMe(): Promise<User | null> {
  try {
    const response = await fetch('/api/accounts/me/');
    return response.ok ? await response.json() : null;
  } catch {
    return null;
  }
}
