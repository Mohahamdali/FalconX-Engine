import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { beforeEach, expect, test, vi } from 'vitest';
import { VerifyEmail } from '../pages/VerifyEmail';

beforeEach(() => window.history.replaceState(null, '', '/verify-email?token=abc:1:xyz'));

test('sends the token and says the email is confirmed', async () => {
  const fetch = vi.fn(async () => new Response(null, { status: 204 }));
  vi.stubGlobal('fetch', fetch);
  render(<VerifyEmail />);

  expect(await screen.findByText('Your email is confirmed.')).toBeVisible();
  const [url, options] = fetch.mock.calls[0] as unknown as [string, RequestInit];
  expect(url).toBe('/api/accounts/verify-email/');
  expect(options.body).toBe('{"token":"abc:1:xyz"}');
});

test('an old link shows the reason and can send a new one', async () => {
  const fetch = vi
    .fn()
    .mockResolvedValueOnce(
      new Response('{"field":null,"error":"This link is too old."}', { status: 400 }),
    )
    .mockResolvedValueOnce(new Response(null, { status: 204 }));
  vi.stubGlobal('fetch', fetch);
  render(<VerifyEmail />);

  expect(await screen.findByText('This link is too old.')).toBeVisible();
  await userEvent.type(screen.getByLabelText('Email'), 'sara@example.com');
  await userEvent.click(screen.getByRole('button', { name: 'Send a new link' }));

  expect(await screen.findByText(/a new link is on its way/)).toBeVisible();
  expect(fetch.mock.calls[1]![0]).toBe('/api/accounts/resend-verification/');
  expect(fetch.mock.calls[1]![1].body).toBe('{"email":"sara@example.com"}');
});
