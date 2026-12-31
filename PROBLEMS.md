# FalconX: what is still open

Updated on 2026-12-31. The problems that are already fixed are in `FIXES.md`.

## Engine

- **No journal yet (rule 3).** All accounts, orders and `client_order_id`s are
  lost when the engine stops. So after a restart, a retry could create a second
  order. This is step 3 in the build order.
- **Memory keeps growing.** The order history, the trades and the
  `client_order_id`s are never removed. Decide what to keep when you build the
  journal.
- **Not connected to the backend.** The gRPC server is also step 3.

## Project

- **`backend/` is only a start.** It has a user model, but no login API yet, and
  it uses SQLite instead of PostgreSQL.
- **`frontend/` is empty.** This is also step 1, the current step.
  The old code is in git, in commit `3120ef9`.
