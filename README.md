# FalconX

A paper trading platform. **Fake money only.**

This version has accounts and login. The trading page is an empty layout: orders,
balances and the connection to the C++ engine come later.

| Folder | What it is |
| --- | --- |
| `*.cpp`, `*.hpp`, `Makefile` | C++ matching engine (not connected yet, build it with `make`) |
| `api/` | Fastify API, SQL migrations and tests |
| `web/` | React app, and the nginx config that serves it and proxies `/api` |

## Run it

You need Docker with Compose.

```sh
cp .env.example .env
sed -i "s|^POSTGRES_PASSWORD=.*|POSTGRES_PASSWORD=$(openssl rand -hex 24)|; s|^JWT_SECRET=.*|JWT_SECRET=$(openssl rand -hex 32)|" .env
docker compose up --build
```

Open <http://localhost:8080>. If that port is in use, change `WEB_PORT` in `.env`.

- Stop: `docker compose down`
- Stop and **delete all accounts**: `docker compose down -v`

The database keeps the password it was first created with. If you change
`POSTGRES_PASSWORD` later, change it in PostgreSQL too.

## Run the tests

```sh
docker compose -f docker-compose.test.yml run --rm --build api-test
docker compose -f docker-compose.test.yml run --rm --build web-test
docker compose -f docker-compose.test.yml down
```

## Develop without rebuilding

Needs Node 22.12 or newer.

```sh
docker run -d --name falconx-dev-db -e POSTGRES_PASSWORD=dev -p 127.0.0.1:5433:5432 postgres:17-alpine

cd api && npm ci
export NODE_ENV=development JWT_SECRET=dev-only-secret-of-at-least-32-characters
export DATABASE_URL=postgres://postgres:dev@127.0.0.1:5433/postgres
npm run migrate && npm run dev

# in a second terminal; open the address it prints
cd web && npm ci && npm run dev
```

## API

| Endpoint | Limit per IP | Notes |
| --- | --- | --- |
| `POST /api/auth/register` | 5/min | `{ email, password }`, password of 12 to 128 characters. Logs you in |
| `POST /api/auth/login` | 10/min | `{ email, password }` |
| `POST /api/auth/refresh` | 30/min | Uses the cookie |
| `POST /api/auth/logout` | | Revokes the session |
| `GET /api/me` | | Needs `Authorization: Bearer <accessToken>` |
| `GET /api/health` | | Also checks the database |

Register, login and refresh return `{ accessToken, expiresIn, user }`.
Errors look like `{ "error": { "code", "message", "fields"? } }`.

## Security notes

- Passwords are hashed with argon2id. Only a SHA-256 hash of each refresh token is stored.
- Refresh tokens change on every use. Using an old one revokes that login everywhere it was copied.
- After logout, an access token that was already issued still works until it expires (15 minutes at most).
- Registering with a used email says so. Hiding that needs email verification, which is not built yet.
- Rate limits are kept in the API's memory: they reset on restart and assume one API container.
- On a real domain, put HTTPS in front. The proxy in front of nginx must then be trusted
  with `set_real_ip_from`, or all users will share one rate limit.
- To make someone an admin, change the `role` column in the database. No endpoint can do it.
