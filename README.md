# FalconX

A paper trading platform. **Fake money only.**

| Folder | What it is | State |
| --- | --- | --- |
| `engine/` | C++ matching engine: risk check, matching, settlement | Works on its own, not connected yet |
| `backend/` | Django API | Runs with PostgreSQL. Accounts are finished: register, confirm email, log in, log out, forgot password |
| `frontend/` | React app | Home page and all the account pages. No trading page yet |
| `nginx/` | The web server's settings | Serves the React app and passes `/api/` to Django |

- `docs/FIXES.md`: what was fixed in the engine, and how
- `docs/PROBLEMS.md`: what is still open

## Engine

Needs `g++` and `make`.

```sh
cd engine
make && ./Falconx-engine   # build and run a small example
make test                  # run the tests
```

## Run everything

Needs Docker with Compose.

```sh
cp .env.example .env
sed -i "s|^POSTGRES_PASSWORD=.*|POSTGRES_PASSWORD=$(openssl rand -hex 24)|; s|^DJANGO_SECRET_KEY=.*|DJANGO_SECRET_KEY=$(openssl rand -hex 32)|" .env
docker compose up -d --build
```

Open <http://localhost:8080>. The health check is at `/api/health`, and the
admin page is at `/admin/`.

To send real emails, put your Brevo API key and a verified sender in `.env`
(see `.env.example`). Without a key, emails are printed in
`docker compose logs backend`.

| Service | Job |
| --- | --- |
| `nginx` | The only one you can reach from outside Docker |
| `backend` | Django |
| `migrate` | Creates or updates the tables, then exits |
| `postgres` | The database |

- After changing the backend or frontend code: `docker compose up -d --build`
- Create an admin: `docker compose exec backend python manage.py createsuperuser`
- Run the tests on PostgreSQL: `docker compose exec backend python manage.py test`
- Logs: `docker compose logs backend`
- Open the database: `docker compose exec postgres psql -U falconx -d falconx`
- Stop: `docker compose down`
- Stop and **delete all data**: `docker compose down -v`

The database keeps the password it was first created with. If you change
`POSTGRES_PASSWORD` later, change it in PostgreSQL too.

## Frontend

Needs Node 22 or newer.

```
frontend/src/
├── pages/       one file for each page, like Register.tsx
├── components/  small parts that pages share
├── lib/         requests to the API, form logic, the country list
├── tests/       one test file for each page
└── main.tsx     chooses the page from the address
```

Start Docker first (it gives the API), then:

```sh
cd frontend
npm install
npm run dev     # http://localhost:5173, updates while you edit
npm test
```

## Backend folders

```
backend/
├── apps/          one folder for each application
│   └── accounts/  users
│       ├── views/       one file for each feature, like register.py
│       ├── tests/       one test file for each feature
│       ├── migrations/  database changes, made by Django
│       ├── models.py    the tables
│       ├── urls.py      the addresses
│       ├── emails.py    the links and emails we send
│       ├── helpers.py   small functions the views share
│       └── admin.py     the admin page
├── config/        settings, web addresses, health check
└── manage.py
```

To add an application, for example `orders`:

```sh
cd backend
mkdir apps/orders
python manage.py startapp orders apps/orders
```

Then set `name = 'apps.orders'` in `apps/orders/apps.py`, and add
`'apps.orders'` to `INSTALLED_APPS` in `config/settings.py`.

## Run only Django, without Docker

Good for quick changes. It uses its own SQLite file, not PostgreSQL, so users
you create here do not exist in Docker.

```sh
cd backend
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
python manage.py migrate
python manage.py runserver   # http://127.0.0.1:8000
```
