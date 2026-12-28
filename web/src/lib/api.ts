import { getSession, setSession, type User } from './session';

export class ApiError extends Error {
  constructor(
    readonly status: number,
    message: string,
    readonly fields: Record<string, string> = {},
  ) {
    super(message);
  }
}

export interface Credentials {
  email: string;
  password: string;
}

interface AuthResponse {
  accessToken: string;
  user: User;
}

async function send<T>(method: string, path: string, body?: unknown, token?: string): Promise<T> {
  let response: Response;
  try {
    response = await fetch(`/api${path}`, {
      method,
      credentials: 'same-origin',
      headers: {
        ...(body !== undefined && { 'Content-Type': 'application/json' }),
        ...(token && { Authorization: `Bearer ${token}` }),
      },
      body: body === undefined ? undefined : JSON.stringify(body),
    });
  } catch {
    throw new ApiError(0, "Can't reach the server. Check your connection and try again.");
  }
  if (response.status === 204) return undefined as T;

  const data = await response.json().catch(() => null);
  if (!response.ok || data === null) {
    throw new ApiError(
      response.status,
      data?.error?.message ?? 'The server is not responding correctly. Try again soon.',
      data?.error?.fields,
    );
  }
  return data as T;
}

/**
 * All tabs share one refresh cookie, and the server treats a second use of it as
 * theft. The lock makes tabs take turns, so each one sends the newest cookie.
 */
function withCookieLock<T>(work: () => Promise<T>): Promise<T> {
  return navigator.locks ? navigator.locks.request('falconx-refresh', work) : work();
}

const startSession = ({ accessToken, user }: AuthResponse) =>
  setSession({ status: 'authenticated', accessToken, user });

let refreshing: Promise<void> | null = null;

/** Gets a new access token. Calls made while one is running share its result. */
export function refreshSession(): Promise<void> {
  refreshing ??= withCookieLock(async () => {
    try {
      startSession(await send<AuthResponse>('POST', '/auth/refresh'));
    } catch (error) {
      if (error instanceof ApiError && error.status === 401) setSession({ status: 'anonymous' });
      throw error;
    }
  }).finally(() => {
    refreshing = null;
  });
  return refreshing;
}

/** Runs on page load: turns the refresh cookie, if there is one, into a session. */
export async function restoreSession() {
  setSession({ status: 'loading' });
  try {
    await refreshSession();
  } catch {
    // A 401 already set "anonymous". Anything else is a server or network problem.
    if (getSession().status === 'loading') setSession({ status: 'unavailable' });
  }
}

const currentToken = () => {
  const session = getSession();
  return session.status === 'authenticated' ? session.accessToken : undefined;
};

/** Sends a request as the logged-in user. On a 401 it refreshes once and retries. */
export async function authorizedRequest<T>(method: string, path: string, body?: unknown) {
  const token = currentToken();
  try {
    return await send<T>(method, path, body, token);
  } catch (error) {
    if (!(error instanceof ApiError) || error.status !== 401) throw error;
    // Another request may have refreshed the token while this one was running.
    if (currentToken() === token) await refreshSession();
    try {
      return await send<T>(method, path, body, currentToken());
    } catch (retryError) {
      if (retryError instanceof ApiError && retryError.status === 401) {
        setSession({ status: 'anonymous' });
      }
      throw retryError;
    }
  }
}

const authenticate = (path: string) => (credentials: Credentials) =>
  withCookieLock(async () => startSession(await send<AuthResponse>('POST', path, credentials)));

export const login = authenticate('/auth/login');
export const register = authenticate('/auth/register');

export const logout = () =>
  withCookieLock(async () => {
    await send<void>('POST', '/auth/logout');
    setSession({ status: 'anonymous' });
  });

export const getMe = async () => (await authorizedRequest<{ user: User }>('GET', '/me')).user;
