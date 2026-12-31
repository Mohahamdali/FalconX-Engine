import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { beforeEach, expect, test, vi } from 'vitest';
import { goHome } from '../lib/page';
import { Home } from '../pages/Home';

vi.mock('../lib/page', () => ({ goHome: vi.fn() }));
beforeEach(() => vi.mocked(goHome).mockClear());

const sara = { id: 1, email: 'sara@example.com', first_name: 'Sara', last_name: 'Alami' };

test('a visitor sees the links to register and log in', async () => {
  vi.stubGlobal('fetch', vi.fn(async () => new Response('{}', { status: 403 })));
  render(<Home />);
  expect(await screen.findByRole('link', { name: 'Create your account' })).toHaveAttribute(
    'href',
    '/register',
  );
  expect(screen.queryByRole('button', { name: 'Log out' })).toBeNull();
});

test('a logged-in user sees their name and can log out', async () => {
  document.cookie = 'csrftoken=secret123';
  const fetch = vi
    .fn()
    .mockResolvedValueOnce(new Response(JSON.stringify(sara)))
    .mockResolvedValueOnce(new Response(null, { status: 204 }));
  vi.stubGlobal('fetch', fetch);
  render(<Home />);
  expect(await screen.findByText('Hello, Sara.')).toBeVisible();
  expect(screen.queryByRole('link', { name: 'Create your account' })).toBeNull();

  await userEvent.click(screen.getByRole('button', { name: 'Log out' }));
  expect(fetch.mock.calls[1]![0]).toBe('/api/accounts/logout/');
  expect(fetch.mock.calls[1]![1].headers['X-CSRFToken']).toBe('secret123');
  expect(goHome).toHaveBeenCalledOnce();
});

test('a failed logout shows a message', async () => {
  vi.stubGlobal(
    'fetch',
    vi
      .fn()
      .mockResolvedValueOnce(new Response(JSON.stringify(sara)))
      .mockRejectedValueOnce(new TypeError('failed')),
  );
  render(<Home />);
  await userEvent.click(await screen.findByRole('button', { name: 'Log out' }));
  expect(await screen.findByText(/Can't reach the server/)).toBeVisible();
  expect(goHome).not.toHaveBeenCalled();
});
