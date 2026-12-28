import cookie from '@fastify/cookie';
import rateLimit from '@fastify/rate-limit';
import Fastify, { type FastifyError, type FastifyServerOptions } from 'fastify';
import { authRoutes, type RateLimits } from './auth/routes.js';
import type { Pool } from './db.js';
import { ApiError } from './errors.js';

export interface AppOptions {
  pool: Pool;
  jwtSecret: string;
  secureCookies: boolean;
  rateLimits?: Partial<RateLimits>;
  logger?: FastifyServerOptions['logger'];
}

const DEFAULT_LIMITS: RateLimits = { register: 5, login: 10, refresh: 30 };

export async function buildApp(options: AppOptions) {
  const app = Fastify({
    logger: options.logger ?? false,
    bodyLimit: 16 * 1024,
    // Only nginx, on the private Docker network, can reach this server, and it
    // always overwrites X-Forwarded-For with the real client address.
    trustProxy: 'loopback, uniquelocal',
  });

  app.setErrorHandler((error: FastifyError | ApiError, request, reply) => {
    if (error instanceof ApiError) {
      const { code, message, fields } = error;
      return reply.code(error.statusCode).send({ error: { code, message, fields } });
    }
    const status = error.statusCode ?? 500;
    if (status === 429) {
      const message = 'Too many attempts. Wait a minute and try again.';
      return reply.code(429).send({ error: { code: 'rate_limited', message } });
    }
    if (status < 500) {
      return reply.code(status).send({ error: { code: 'bad_request', message: 'Invalid request.' } });
    }
    request.log.error({ err: error }, 'request failed');
    const message = 'Something went wrong. Try again.';
    return reply.code(500).send({ error: { code: 'internal_error', message } });
  });
  app.setNotFoundHandler((_request, reply) =>
    reply.code(404).send({ error: { code: 'not_found', message: 'Not found.' } }),
  );

  await app.register(cookie);
  await app.register(rateLimit, { global: false });

  app.get('/api/health', { logLevel: 'warn' }, async (request, reply) => {
    try {
      await options.pool.query('SELECT 1');
      return { status: 'ok' };
    } catch (error) {
      request.log.error({ err: error }, 'health check failed');
      return reply.code(503).send({ status: 'unavailable' });
    }
  });

  await app.register(authRoutes, {
    pool: options.pool,
    jwtSecret: options.jwtSecret,
    secureCookies: options.secureCookies,
    rateLimits: { ...DEFAULT_LIMITS, ...options.rateLimits },
  });
  return app;
}
