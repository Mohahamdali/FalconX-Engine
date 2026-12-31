import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { expect, test, vi } from 'vitest';
import { ForgotPassword } from '../pages/ForgotPassword';
import { ResetPassword } from '../pages/ResetPassword';

test('forgot password sends the email address', async () => {
  const fetch = vi.fn(async () => new Response(null, { status: 204 }));
  vi.stubGlobal('fetch', fetch);
  render(<ForgotPassword />);
  await userEvent.type(screen.getByLabelText('Email'), 'sara@example.com');
  await userEvent.click(screen.getByRole('button', { name: 'Send the link' }));

  expect(await screen.findByText(/If sara@example.com has an account/)).toBeVisible();
  expect(fetch).toHaveBeenCalledWith(
    '/api/accounts/forgot-password/',
    expect.objectContaining({ body: '{"email":"sara@example.com"}' }),
  );
});

test('reset password sends the token from the link', async () => {
  window.history.replaceState(null, '', '/reset-password?token=abc:1:xyz');
  const fetch = vi.fn(async () => new Response(null, { status: 204 }));
  vi.stubGlobal('fetch', fetch);
  render(<ResetPassword />);
  await userEvent.type(screen.getByLabelText('New password'), 'blue-falcon-92');
  await userEvent.click(screen.getByRole('button', { name: 'Save password' }));

  expect(await screen.findByText('Your password is changed.')).toBeVisible();
  expect(fetch).toHaveBeenCalledWith(
    '/api/accounts/reset-password/',
    expect.objectContaining({ body: '{"password":"blue-falcon-92","token":"abc:1:xyz"}' }),
  );
});

test('an old reset link shows the reason', async () => {
  const body = '{"field":null,"error":"This link is too old."}';
  vi.stubGlobal('fetch', vi.fn(async () => new Response(body, { status: 400 })));
  render(<ResetPassword />);
  await userEvent.type(screen.getByLabelText('New password'), 'blue-falcon-92');
  await userEvent.click(screen.getByRole('button', { name: 'Save password' }));
  expect(await screen.findByText('This link is too old.')).toBeVisible();
});
