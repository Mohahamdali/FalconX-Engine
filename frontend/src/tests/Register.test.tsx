import { fireEvent, render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { expect, test, vi } from 'vitest';
import { Register } from '../pages/Register';

function fakeServer(status: number, body: unknown) {
  const fetch = vi.fn(async () => new Response(JSON.stringify(body), { status }));
  vi.stubGlobal('fetch', fetch);
  return fetch;
}

async function fillForm(changes: Record<string, string> = {}) {
  const values = {
    'First name': 'Sara',
    'Last name': 'Alami',
    Email: 'sara@example.com',
    Password: 'blue-falcon-92',
    ...changes,
  };
  for (const [label, value] of Object.entries(values)) {
    if (value) await userEvent.type(screen.getByLabelText(label), value);
  }
  fireEvent.input(screen.getByLabelText('Date of birth'), {
    target: { value: changes['Date of birth'] ?? '1995-04-20' },
  });
}

const submit = () => userEvent.click(screen.getByRole('button', { name: 'Create account' }));

test('sends the form to the API and says to check the email', async () => {
  const fetch = fakeServer(201, { id: 1 });
  render(<Register />);
  await fillForm();
  await userEvent.type(screen.getByLabelText('Phone'), '+212 600000000');
  await userEvent.selectOptions(screen.getByLabelText('Country'), 'Morocco');
  await submit();

  expect(await screen.findByText(/We sent a link to sara@example.com/)).toBeVisible();
  const [url, options] = fetch.mock.calls[0] as unknown as [string, RequestInit];
  expect(url).toBe('/api/accounts/register/');
  expect(JSON.parse(options.body as string)).toEqual({
    first_name: 'Sara',
    last_name: 'Alami',
    email: 'sara@example.com',
    password: 'blue-falcon-92',
    date_of_birth: '1995-04-20',
    phone: '+212 600000000',
    country: 'MA',
  });
});

test('an empty form shows every error and sends nothing', async () => {
  const fetch = fakeServer(201, {});
  render(<Register />);
  await submit();

  expect(screen.getByText('First name is required.')).toBeVisible();
  expect(screen.getByText('Last name is required.')).toBeVisible();
  expect(screen.getByText('Email is required.')).toBeVisible();
  expect(screen.getByText('Password is required.')).toBeVisible();
  expect(screen.getByText('Enter your full date of birth.')).toBeVisible();
  expect(screen.getByLabelText('First name')).toHaveFocus();
  expect(fetch).not.toHaveBeenCalled();
});

test.each([
  ['Email', 'sara@', 'Email is not valid.'],
  ['Password', 'short', 'Use at least 10 characters.'],
  ['Date of birth', `${new Date().getFullYear() - 10}-01-01`, 'You must be at least 18 years old.'],
])('wrong %s is stopped before sending', async (label, value, message) => {
  const fetch = fakeServer(201, {});
  render(<Register />);
  await fillForm({ [label]: value });
  await submit();

  expect(screen.getByText(message)).toBeVisible();
  expect(fetch).not.toHaveBeenCalled();
});

test('an error from the server appears under its field and goes away on typing', async () => {
  fakeServer(409, { field: 'email', error: 'This email is already used.' });
  render(<Register />);
  await fillForm();
  await submit();

  const email = screen.getByLabelText('Email');
  expect(await screen.findByText('This email is already used.')).toBeVisible();
  expect(email).toHaveFocus();
  expect(email).toBeInvalid();
  expect(email).toHaveValue('sara@example.com');

  await userEvent.type(email, 'x');
  expect(screen.queryByText('This email is already used.')).toBeNull();
});

test.each([
  [429, { detail: 'Request was throttled.' }, /Too many tries/],
  [500, 'not our format', /Something went wrong/],
  [400, { field: null, error: 'Send a JSON object.' }, /Send a JSON object/],
])('status %i shows a message above the button', async (status, body, message) => {
  fakeServer(status, body);
  render(<Register />);
  await fillForm();
  await submit();

  expect(await screen.findByText(message)).toBeVisible();
});

test('no connection shows a message', async () => {
  vi.stubGlobal('fetch', vi.fn().mockRejectedValue(new TypeError('failed')));
  render(<Register />);
  await fillForm();
  await submit();

  expect(await screen.findByText(/Can't reach the server/)).toBeVisible();
});

test('a second click while sending does not send twice', async () => {
  const fetch = vi.fn(() => new Promise(() => {}));
  vi.stubGlobal('fetch', fetch);
  render(<Register />);
  await fillForm();
  await submit();
  await userEvent.click(screen.getByRole('button', { name: 'Creating account…' }));

  expect(fetch).toHaveBeenCalledTimes(1);
});

test('the password can be shown and hidden', async () => {
  render(<Register />);
  const password = screen.getByLabelText('Password');
  expect(password).toHaveAttribute('type', 'password');
  await userEvent.click(screen.getByRole('button', { name: 'Show password' }));
  expect(password).toHaveAttribute('type', 'text');
  await userEvent.click(screen.getByRole('button', { name: 'Hide password' }));
  expect(password).toHaveAttribute('type', 'password');
});
