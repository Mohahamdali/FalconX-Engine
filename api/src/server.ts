import { buildApp } from './app.js';
import { loadConfig } from './config.js';
import { createPool } from './db.js';

const config = loadConfig();
const pool = createPool(config.databaseUrl);
const app = await buildApp({
  pool,
  jwtSecret: config.jwtSecret,
  secureCookies: config.production,
  // Fastify logs method, URL and status only; redact is a second safety net.
  logger: { redact: ['req.headers.authorization', 'req.headers.cookie', 'res.headers["set-cookie"]'] },
});
pool.on('error', (err) => app.log.error({ err }, 'idle database connection failed'));

for (const signal of ['SIGINT', 'SIGTERM'] as const) {
  process.once(signal, async () => {
    await app.close();
    await pool.end();
  });
}

await app.listen({ host: config.host, port: config.port });
