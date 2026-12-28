import { render, screen, waitFor } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { MemoryRouter } from 'react-router';
import { beforeEach, describe, expect, it, vi } from 'vitest';
import { App } from '../App';
import { authorizedRequest } from '../lib/api';
import { setSession } from '../lib/session';

const user = {
  id: 'user-1',
  email: 'trader@example.com',
  role: 'user' as const,
  createdAt: '2026-01-01T00:00:00.000Z',
};

type Handler = (init: RequestInit) => Response | Promise<Response>;
const json = (status: number, body: unknown) => Response.json(body, { status });
const unauthorized = () => json(401, { error: { message: 'Please log in to continue.' } });
const session = (accessToken = 'token') => json(200, { accessToken, user });

/** Replaces the network with the given routes. Any other request fails the test. */
function mockApi(routes: Record<string, Handler>) {
  const fetchMock = vi.fn(async (url: string, init: RequestInit) => {
    const key = `${init.method} ${url}`;
    const handler = routes[key];
    if (!handler) throw new Error(`unexpected request: ${key}`);
    return handler(init);
  });
  vi.stubGlobal('fetch', fetchMock);
  return (key: string) => fetchMock.mock.calls.filter(([u, i]) => `${i.method} ${u}` === key).length;
}

const open = (path: string) =>
  render(
    <MemoryRouter initialEntries={[path]}>
      <App />
    </MemoryRouter>,
  );

beforeEach(() => setSession({ status: 'loading' }));

describe('login form', () => {
  it('shows field errors, focuses the first one and sends nothing', async () => {
    const calls = mockApi({ 'POST /api/auth/refresh': unauthorized });
    open('/login');
    await userEvent.click(await screen.findByRole('button', { name: 'Log in' }));

    const email = screen.getByLabelText('Email');
    expect(email).toHaveFocus();
    expect(email).toBeInvalid();
    expect(email).toHaveAccessibleDescription('Enter your email address.');
    expect(screen.getByLabelText('Password')).toHaveAccessibleDescription('Enter your password.');
    expect(calls('POST /api/auth/login')).toBe(0);
  });

  it('shows the loading state, then the server error', async () => {
    let respond!: (response: Response) => void;
    mockApi({
      'POST /api/auth/refresh': unauthorized,
      'POST /api/auth/login': () => new Promise((resolve) => (respond = resolve)),
    });
    open('/login');
    await userEvent.type(await screen.findByLabelText('Email'), 'trader@example.com');
    await userEvent.type(screen.getByLabelText('Password'), 'wrong{Enter}');

    expect(await screen.findByRole('button', { name: 'Logging in…' })).toBeInTheDocument();
    respond(json(401, { error: { message: 'Wrong email or password.' } }));
    expect(await screen.findByText('Wrong email or password.')).toBeInTheDocument();
    expect(screen.getByRole('alert')).toHaveTextContent('Wrong email or password.');
  });

  it('shows and hides the password', async () => {
    mockApi({ 'POST /api/auth/refresh': unauthorized });
    open('/login');
    const password = await screen.findByLabelText('Password');
    expect(password).toHaveAttribute('type', 'password');
    await userEvent.click(screen.getByRole('button', { name: 'Show password' }));
    expect(password).toHaveAttribute('type', 'text');
    await userEvent.click(screen.getByRole('button', { name: 'Hide password' }));
    expect(password).toHaveAttribute('type', 'password');
  });
});

describe('register form', () => {
  it('requires 12 characters and shows field errors from the server', async () => {
    mockApi({
      'POST /api/auth/refresh': unauthorized,
      'POST /api/auth/register': () =>
        json(409, { error: { message: 'Taken.', fields: { email: 'Taken.' } } }),
    });
    open('/register');
    await userEvent.type(await screen.findByLabelText('Email'), 'trader@example.com');
    const password = screen.getByLabelText('Password');
    await userEvent.type(password, 'elevenchars{Enter}');
    expect(password).toHaveAccessibleDescription('Use at least 12 characters.');

    await userEvent.type(password, '!{Enter}');
    await waitFor(() =>
      expect(screen.getByLabelText('Email')).toHaveAccessibleDescription('Taken.'),
    );
    await userEvent.type(screen.getByLabelText('Email'), 'x');
    expect(screen.queryByText('Taken.')).not.toBeInTheDocument();
  });
});

describe('routes and session', () => {
  it('redirects /trade to /login without a session', async () => {
    mockApi({ 'POST /api/auth/refresh': unauthorized });
    open('/trade');
    expect(await screen.findByRole('heading', { name: 'Log in' })).toBeInTheDocument();
    expect(screen.queryByText('Order book')).not.toBeInTheDocument();
  });

  it('restores the session on load, then logs out, storing no token', async () => {
    mockApi({
      'POST /api/auth/refresh': () => session(),
      'GET /api/me': () => json(200, { user }),
      'POST /api/auth/logout': () => new Response(null, { status: 204 }),
    });
    open('/trade');
    expect(await screen.findByText('trader@example.com')).toBeInTheDocument();
    expect(screen.getAllByText('Coming soon')).toHaveLength(4);
    expect(localStorage).toHaveLength(0);
    expect(sessionStorage).toHaveLength(0);

    await userEvent.click(screen.getByRole('button', { name: 'Log out' }));
    expect(await screen.findByRole('heading', { name: 'Log in' })).toBeInTheDocument();
  });

  it('offers a retry when the server is down, instead of logging out', async () => {
    let up = false;
    mockApi({
      'POST /api/auth/refresh': () => (up ? session() : new Response('bad gateway', { status: 502 })),
      'GET /api/me': () => json(200, { user }),
    });
    open('/trade');
    const retry = await screen.findByRole('button', { name: 'Try again' });
    up = true;
    await userEvent.click(retry);
    expect(await screen.findByText('trader@example.com')).toBeInTheDocument();
  });
});

describe('authorizedRequest', () => {
  const expired = () => setSession({ status: 'authenticated', user, accessToken: 'old' });
  const needsNewToken: Handler = (init) =>
    new Headers(init.headers).get('Authorization') === 'Bearer new'
      ? json(200, { ok: true })
      : unauthorized();

  it('shares one refresh between parallel requests and retries each once', async () => {
    const calls = mockApi({
      'POST /api/auth/refresh': () => session('new'),
      'GET /api/thing': needsNewToken,
    });
    expired();
    const results = await Promise.all([1, 2, 3].map(() => authorizedRequest('GET', '/thing')));
    expect(results).toEqual([{ ok: true }, { ok: true }, { ok: true }]);
    expect(calls('POST /api/auth/refresh')).toBe(1);
    expect(calls('GET /api/thing')).toBe(6);
  });

  it('stops after one retry', async () => {
    const calls = mockApi({
      'POST /api/auth/refresh': () => session('new'),
      'GET /api/thing': unauthorized,
    });
    expired();
    await expect(authorizedRequest('GET', '/thing')).rejects.toMatchObject({ status: 401 });
    expect(calls('POST /api/auth/refresh')).toBe(1);
    expect(calls('GET /api/thing')).toBe(2);
  });
});
