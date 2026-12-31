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

- **The engine is not a Docker service yet.** It is a program that runs an
  example and exits. It becomes a service with the gRPC server in step 3.
- **There is no trading page yet.** That is step 5. The market on the home page
  is only an example with random numbers.
- **The limits on tries are counted in each Django worker.** Docker runs two, so
  "5 a minute" can be up to 10. A shared cache like Redis fixes it.
- **HTTPS settings for production are missing**, like cookies that only travel
  over HTTPS. This is step 6.
