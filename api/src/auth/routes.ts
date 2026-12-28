import type { FastifyInstance, FastifyReply, FastifyRequest } from 'fastify';
import { z } from 'zod';
import type { Pool } from '../db.js';
import { ApiError, unauthorized, type FieldErrors } from '../errors.js';
import { checkPassword, hashPassword } from './passwords.js';
import { endSession, rotateSession, startSession } from './sessions.js';
import { ACCESS_TOKEN_SECONDS, createAccessTokens, REFRESH_TOKEN_SECONDS } from './tokens.js';
import { createUser, findUserByEmail, findUserById, type User } from './users.js';

export const REFRESH_COOKIE = 'refresh_token';

/** Requests allowed per minute, per client IP. */
export interface RateLimits {
  register: number;
  login: number;
  refresh: number;
}

const email = z
  .string('Enter your email address.')
  .trim()
  .toLowerCase()
  .max(254, 'This email address is too long.')
  .pipe(z.email('Enter a valid email address.'));

// strictObject rejects unknown keys, so a "role" in the body is an error.
const registerBody = z.strictObject({
  email,
  password: z
    .string('Enter a password.')
    .min(12, 'Use at least 12 characters.')
    .max(128, 'Use at most 128 characters.'),
});

const loginBody = z.strictObject({
  email,
  password: z.string('Enter your password.').min(1, 'Enter your password.').max(128, 'Use at most 128 characters.'),
});

function parse<T>(schema: z.ZodType<T>, body: unknown): T {
  const result = schema.safeParse(body);
  if (result.success) return result.data;
  const fields: FieldErrors = {};
  for (const issue of result.error.issues) {
    if (issue.path.length) fields[issue.path.join('.')] ??= issue.message;
  }
  throw new ApiError(400, 'validation_error', 'Check the form and try again.', fields);
}

interface Options {
  pool: Pool;
  jwtSecret: string;
  secureCookies: boolean;
  rateLimits: RateLimits;
}

export async function authRoutes(app: FastifyInstance, options: Options) {
  const { pool, rateLimits } = options;
  const accessTokens = createAccessTokens(options.jwtSecret);
  const cookie = {
    path: '/api/auth',
    httpOnly: true,
    sameSite: 'strict',
    secure: options.secureCookies,
  } as const;
  const limit = (max: number) => ({ config: { rateLimit: { max, timeWindow: '1 minute' } } });

  app.addHook('onSend', async (_request, reply) => {
    reply.header('cache-control', 'no-store');
  });

  async function sendSession(reply: FastifyReply, user: User, refreshToken: string) {
    reply.setCookie(REFRESH_COOKIE, refreshToken, { ...cookie, maxAge: REFRESH_TOKEN_SECONDS });
    return { accessToken: await accessTokens.sign(user.id), expiresIn: ACCESS_TOKEN_SECONDS, user };
  }

  async function requireUser(request: FastifyRequest): Promise<User> {
    const token = /^Bearer (\S+)$/i.exec(request.headers.authorization ?? '')?.[1];
    const userId = token ? await accessTokens.verify(token) : null;
    const user = userId ? await findUserById(pool, userId) : null;
    if (!user) throw unauthorized();
    return user;
  }

  app.post('/api/auth/register', limit(rateLimits.register), async (request, reply) => {
    const input = parse(registerBody, request.body);
    const user = await createUser(pool, input.email, await hashPassword(input.password));
    if (!user) {
      const message = 'An account with this email already exists.';
      throw new ApiError(409, 'email_taken', message, { email: message });
    }
    reply.code(201);
    return sendSession(reply, user, await startSession(pool, user.id));
  });

  app.post('/api/auth/login', limit(rateLimits.login), async (request, reply) => {
    const input = parse(loginBody, request.body);
    const found = await findUserByEmail(pool, input.email);
    const valid = await checkPassword(found?.passwordHash, input.password);
    if (!found || !valid) {
      throw new ApiError(401, 'invalid_credentials', 'Wrong email or password.');
    }
    return sendSession(reply, found.user, await startSession(pool, found.user.id));
  });

  app.post('/api/auth/refresh', limit(rateLimits.refresh), async (request, reply) => {
    const token = request.cookies[REFRESH_COOKIE];
    const result = token ? await rotateSession(pool, token) : null;
    if (result?.status === 'reused') {
      request.log.warn({ userId: result.userId }, 'refresh token reused, session family revoked');
    }
    const user = result?.status === 'ok' ? await findUserById(pool, result.userId) : null;
    if (result?.status !== 'ok' || !user) {
      reply.clearCookie(REFRESH_COOKIE, cookie);
      throw unauthorized();
    }
    return sendSession(reply, user, result.refreshToken);
  });

  app.post('/api/auth/logout', async (request, reply) => {
    const token = request.cookies[REFRESH_COOKIE];
    if (token) await endSession(pool, token);
    return reply.clearCookie(REFRESH_COOKIE, cookie).code(204).send();
  });

  app.get('/api/me', async (request) => ({ user: await requireUser(request) }));
}
