import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { beforeEach, expect, test, vi } from 'vitest';
import { goHome } from '../lib/page';
import { Login } from '../pages/Login';

vi.mock('../lib/page', () => ({ goHome: vi.fn() }));
beforeEach(() => vi.mocked(goHome).mockClear());

function fakeServer(status: number, body: unknown = {}) {
  const fetch = vi.fn(async () => new Response(JSON.stringify(body), { status }));
  vi.stubGlobal('fetch', fetch);
  return fetch;
}

async function logIn() {
  render(<Login />);
  await userEvent.type(screen.getByLabelText('Email'), 'sara@example.com');
  await userEvent.type(screen.getByLabelText('Password'), 'blue-falcon-92');
  await userEvent.click(screen.getByRole('button', { name: 'Log in' }));
}

test('logs in and goes to the home page', async () => {
  const fetch = fakeServer(200);
  await logIn();
  const [url, options] = fetch.mock.calls[0] as unknown as [string, RequestInit];
  expect(url).toBe('/api/accounts/login/');
  expect(options.body).toBe('{"email":"sara@example.com","password":"blue-falcon-92"}');
  expect(goHome).toHaveBeenCalledOnce();
});

test('a wrong password shows a message and stays on the page', async () => {
  fakeServer(401, { field: null, error: 'Email or password is wrong.' });
  await logIn();
  expect(await screen.findByText('Email or password is wrong.')).toBeVisible();
  expect(screen.queryByRole('button', { name: 'Send a new link' })).toBeNull();
  expect(goHome).not.toHaveBeenCalled();
});

test('an unconfirmed email offers a new link', async () => {
  fakeServer(403, { field: null, error: 'Confirm your email first.' });
  await logIn();
  expect(await screen.findByRole('button', { name: 'Send a new link' })).toBeVisible();
});

test('an empty form sends nothing', async () => {
  const fetch = fakeServer(200);
  render(<Login />);
  await userEvent.click(screen.getByRole('button', { name: 'Log in' }));
  expect(screen.getByText('Email is required.')).toBeVisible();
  expect(screen.getByText('Password is required.')).toBeVisible();
  expect(fetch).not.toHaveBeenCalled();
});
