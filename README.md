# FalconX

A paper trading platform. **Fake money only.**

| Folder | What it is | State |
| --- | --- | --- |
| `engine/` | C++ matching engine: risk check, matching, settlement | Works on its own, not connected yet |
| `backend/` | Django API | Starts, has a user model. No API yet, uses SQLite for now |
| `frontend/` | React app | Empty |

- `FIXES.md`: what was fixed in the engine, and how
- `PROBLEMS.md`: what is still open

## Engine

Needs `g++` and `make`.

```sh
cd engine
make && ./Falconx-engine   # build and run a small example
make test                  # run the tests
```

## Backend

Needs Python 3.12 or newer, and `DJANGO_SECRET_KEY` in `.env` (see `.env.example`).

```sh
cd backend
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
python manage.py migrate
python manage.py runserver   # http://127.0.0.1:8000
python manage.py test
```

## Database

Needs Docker with Compose.

```sh
cp .env.example .env
sed -i "s|^POSTGRES_PASSWORD=.*|POSTGRES_PASSWORD=$(openssl rand -hex 24)|" .env
docker compose up -d
docker compose exec postgres psql -U falconx -d falconx
```

- Stop: `docker compose down`
- Stop and **delete all data**: `docker compose down -v`

The database keeps the password it was first created with. If you change
`POSTGRES_PASSWORD` later, change it in PostgreSQL too.
