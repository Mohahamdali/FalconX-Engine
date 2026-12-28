import { randomUUID } from 'node:crypto';
import { Writable } from 'node:stream';
import pg from 'pg';
import { afterAll, beforeAll, beforeEach, describe, expect, it } from 'vitest';
import { buildApp, type AppOptions } from '../src/app.js';
import { createPool, type Pool } from '../src/db.js';
import { runMigrations } from '../src/migrations.js';

const baseUrl = process.env.TEST_DATABASE_URL;
if (!baseUrl) throw new Error('Set TEST_DATABASE_URL to a PostgreSQL 17 server used only for tests');

const PASSWORD = 'correct horse battery';
const JWT_SECRET = 'test-secret-that-is-longer-than-32-characters';
const database = `test_${randomUUID().replaceAll('-', '')}`;

let admin: pg.Client;
let pool: Pool;
let app: Awaited<ReturnType<typeof buildApp>>;
const logs: string[] = [];

const makeApp = (overrides: Partial<AppOptions> = {}) =>
  buildApp({
    pool,
    jwtSecret: JWT_SECRET,
    secureCookies: true,
    rateLimits: { register: 1000, login: 1000, refresh: 1000 },
    ...overrides,
  });

beforeAll(async () => {
  admin = new pg.Client({ connectionString: baseUrl });
  await admin.connect();
  await admin.query(`CREATE DATABASE ${database}`);
  const url = new URL(baseUrl);
  url.pathname = `/${database}`;
  pool = createPool(url.href);
  await runMigrations(pool);
  const stream = new Writable({
    write(chunk, _encoding, done) {
      logs.push(String(chunk));
      done();
    },
  });
  app = await makeApp({ logger: { level: 'trace', stream } });
});

afterAll(async () => {
  await app?.close();
  await pool?.end();
  await admin?.query(`DROP DATABASE IF EXISTS ${database}`);
  await admin?.end();
});

beforeEach(async () => {
  await pool.query('TRUNCATE users CASCADE');
});

const post = (path: string, payload?: object, refreshToken?: string, target = app) =>
  target.inject({
    method: 'POST',
    url: `/api/auth/${path}`,
    ...(payload && { payload }),
    ...(refreshToken && { cookies: { refresh_token: refreshToken } }),
  });
type Response = Awaited<ReturnType<typeof post>>;

const refreshCookie = (res: Response) => {
  const cookie = res.cookies.find((c) => c.name === 'refresh_token');
  if (!cookie) throw new Error('no refresh cookie in response');
  return cookie;
};
const register = (email = 'trader@example.com') => post('register', { email, password: PASSWORD });
const me = (token?: string) =>
  app.inject({ url: '/api/me', headers: token ? { authorization: `Bearer ${token}` } : {} });

describe('register', () => {
  it('creates a user and a session, storing only hashes', async () => {
    const res = await register('Trader@Example.com');
    expect(res.statusCode).toBe(201);
    expect(res.json().user).toMatchObject({ email: 'trader@example.com', role: 'user' });
    expect(res.body).not.toContain('argon2');

    const cookie = refreshCookie(res);
    expect(cookie).toMatchObject({
      httpOnly: true,
      secure: true,
      sameSite: 'Strict',
      path: '/api/auth',
      maxAge: 604800,
    });
    const user = (await pool.query('SELECT * FROM users')).rows[0];
    expect(user.password_hash).toMatch(/^\$argon2id\$/);
    const session = (await pool.query('SELECT * FROM sessions')).rows[0];
    expect(session.refresh_token_hash).toMatch(/^[0-9a-f]{64}$/);
    expect(session.refresh_token_hash).not.toBe(cookie.value);
  });

  it('rejects a duplicate email whatever its letter case', async () => {
    await register();
    const res = await register('TRADER@example.com');
    expect(res.statusCode).toBe(409);
    expect(res.json().error).toMatchObject({ code: 'email_taken' });
  });

  it('allows only one of two simultaneous registrations', async () => {
    const codes = (await Promise.all([register(), register()])).map((r) => r.statusCode);
    expect(codes.sort()).toEqual([201, 409]);
  });

  it('returns field errors for invalid input', async () => {
    const res = await post('register', { email: 'nope', password: 'elevenchars' });
    expect(res.statusCode).toBe(400);
    expect(Object.keys(res.json().error.fields).sort()).toEqual(['email', 'password']);
    expect((await post('register')).statusCode).toBe(400);
  });

  it('refuses a role in the request', async () => {
    const res = await post('register', { email: 'a@example.com', password: PASSWORD, role: 'admin' });
    expect(res.statusCode).toBe(400);
    expect((await pool.query('SELECT 1 FROM users')).rowCount).toBe(0);
  });
});

describe('login', () => {
  it('logs in with a different email case', async () => {
    await register();
    const res = await post('login', { email: 'TRADER@example.com', password: PASSWORD });
    expect(res.statusCode).toBe(200);
    expect((await me(res.json().accessToken)).statusCode).toBe(200);
  });

  it('gives the same answer for a wrong password and an unknown email', async () => {
    await register();
    const wrong = await post('login', { email: 'trader@example.com', password: 'wrong' });
    const unknown = await post('login', { email: 'nobody@example.com', password: 'wrong' });
    expect(wrong.statusCode).toBe(401);
    expect(unknown.statusCode).toBe(401);
    expect(unknown.body).toBe(wrong.body);
    expect(wrong.cookies).toEqual([]);
  });

  it('takes similar time for a wrong password and an unknown email', async () => {
    await register();
    const median = async (email: string) => {
      const times: number[] = [];
      for (let i = 0; i < 15; i++) {
        const start = performance.now();
        await post('login', { email, password: 'wrong' });
        times.push(performance.now() - start);
      }
      return times.sort((a, b) => a - b)[7]!;
    };
    const ratio = (await median('nobody@example.com')) / (await median('trader@example.com'));
    // Without the dummy hash this ratio is far below 0.5.
    expect(ratio).toBeGreaterThan(0.5);
    expect(ratio).toBeLessThan(2);
  });
});

describe('GET /api/me', () => {
  it('returns the user for a valid token', async () => {
    const { accessToken, user } = (await register()).json();
    const res = await me(accessToken);
    expect(res.statusCode).toBe(200);
    expect(res.json()).toEqual({ user });
  });

  it('rejects missing, tampered, unsigned and expired tokens', async () => {
    const { accessToken, user } = (await register()).json();
    const encode = (value: object) => Buffer.from(JSON.stringify(value)).toString('base64url');
    const claims = JSON.parse(Buffer.from(accessToken.split('.')[1], 'base64url').toString());
    expect(claims.exp - claims.iat).toBe(900);
    const { SignJWT } = await import('jose');
    const expired = await new SignJWT({ ...claims, exp: claims.iat - 1 })
      .setProtectedHeader({ alg: 'HS256' })
      .sign(new TextEncoder().encode(JWT_SECRET));

    expect((await me()).statusCode).toBe(401);
    expect((await me(`${encode({ alg: 'none' })}.${encode({ ...claims, sub: user.id })}.`)).statusCode).toBe(401);
    const [head, , signature] = accessToken.split('.');
    expect((await me(`${head}.${encode({ ...claims, sub: randomUUID() })}.${signature}`)).statusCode).toBe(401);
    expect((await me(expired)).statusCode).toBe(401);
  });
});

describe('refresh', () => {
  it('rotates the token on every use', async () => {
    const first = refreshCookie(await register()).value;
    const res = await post('refresh', undefined, first);
    expect(res.statusCode).toBe(200);
    expect((await me(res.json().accessToken)).statusCode).toBe(200);
    const second = refreshCookie(res).value;
    expect(second).not.toBe(first);
    expect((await post('refresh', undefined, second)).statusCode).toBe(200);
  });

  it('revokes the whole family when an old token is reused, and no other family', async () => {
    const first = refreshCookie(await register()).value;
    const other = refreshCookie(
      await post('login', { email: 'trader@example.com', password: PASSWORD }),
    ).value;
    const second = refreshCookie(await post('refresh', undefined, first)).value;

    const reused = await post('refresh', undefined, first);
    expect(reused.statusCode).toBe(401);
    expect(refreshCookie(reused).value).toBe('');
    expect((await post('refresh', undefined, second)).statusCode).toBe(401);
    expect((await post('refresh', undefined, other)).statusCode).toBe(200);
  });

  it('leaves no usable session when one token is used twice at the same time', async () => {
    const token = refreshCookie(await register()).value;
    const results = await Promise.all([1, 2, 3].map(() => post('refresh', undefined, token)));
    expect(results.map((r) => r.statusCode).sort()).toEqual([200, 401, 401]);
    const live = await pool.query('SELECT 1 FROM sessions WHERE revoked_at IS NULL');
    expect(live.rowCount).toBe(0);
  });

  it('rejects missing, unknown and expired tokens', async () => {
    const token = refreshCookie(await register()).value;
    expect((await post('refresh')).statusCode).toBe(401);
    expect((await post('refresh', undefined, 'unknown')).statusCode).toBe(401);
    await pool.query("UPDATE sessions SET expires_at = now() - interval '1 second'");
    expect((await post('refresh', undefined, token)).statusCode).toBe(401);
  });
});

describe('logout', () => {
  it('revokes the session and clears the cookie', async () => {
    const token = refreshCookie(await register()).value;
    const res = await post('logout', undefined, token);
    expect(res.statusCode).toBe(204);
    expect(refreshCookie(res)).toMatchObject({ value: '', path: '/api/auth' });
    expect((await post('refresh', undefined, token)).statusCode).toBe(401);
  });

  it('succeeds without a session', async () => {
    expect((await post('logout')).statusCode).toBe(204);
  });
});

describe('rate limit', () => {
  it.each([
    ['register', 5],
    ['login', 10],
    ['refresh', 30],
  ])('limits %s to %i requests a minute per client', async (path, max) => {
    const limited = await makeApp({ rateLimits: {} });
    try {
      const send = (ip: string) =>
        limited.inject({
          method: 'POST',
          url: `/api/auth/${path}`,
          payload: {},
          headers: { 'x-forwarded-for': ip },
        });
      for (let i = 0; i < max; i++) expect((await send('203.0.113.1')).statusCode).not.toBe(429);
      const blocked = await send('203.0.113.1');
      expect(blocked.statusCode).toBe(429);
      expect(blocked.json().error.code).toBe('rate_limited');
      expect((await send('203.0.113.2')).statusCode).not.toBe(429);
    } finally {
      await limited.close();
    }
  });
});

it('reports health', async () => {
  const res = await app.inject({ url: '/api/health' });
  expect(res.json()).toEqual({ status: 'ok' });
});

it('never logs passwords or tokens', async () => {
  logs.length = 0;
  const res = await register();
  const refreshToken = refreshCookie(res).value;
  const { accessToken } = res.json();
  await post('login', { email: 'trader@example.com', password: PASSWORD });
  await post('login', { email: 'trader@example.com', password: 'a-wrong-password' });
  await post('refresh', undefined, refreshToken);
  await post('refresh', undefined, refreshToken);
  await me(accessToken);

  const output = logs.join('');
  expect(output).toContain('session family revoked');
  for (const secret of [PASSWORD, 'a-wrong-password', refreshToken, accessToken]) {
    expect(output).not.toContain(secret);
  }
});

it('runs migrations only once', async () => {
  expect(await runMigrations(pool)).toEqual([]);
});
