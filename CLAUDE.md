# FalconX: trading platform (fake money only)

## Architecture
Browser (React) -> nginx -> Django backend -> C++ engine
                                  |
                              PostgreSQL

- frontend/: React, Vite, TypeScript, Tailwind. Display only, never trusted.
- backend/: Django, Django REST Framework (DRF). Accounts, validation, API, history.
- engine/: C++. Risk check, matching, settlement. All C++ files and the Makefile live here.
- PostgreSQL: users, and a copy of orders, trades and balances for queries.
- gRPC connects backend and engine (contract in proto/). Not built yet.
- WebSocket uses Django Channels with Redis. Not built yet.

## Rules that must never break
1. Only the engine changes balances. Django never edits them directly.
2. Money and quantities are integers in the smallest unit. Never floats.
3. The engine writes each command to its journal on disk before processing it, and replays the journal after a restart.
4. Only one engine runs per journal.
5. Engine events have sequence numbers. The backend saves each event and its number in one database transaction, so replays never create duplicates.
6. Each order has a client_order_id, so a retry never creates two orders.
7. Total cash and total assets never change because of a trade or a cancel. If fees are added, they go to a platform account.
8. Users can only see and cancel their own orders.

## Infrastructure
- Development: Docker Compose on my computer
- Production: one Ubuntu server with Docker Compose
- Public: only nginx, ports 80 and 443 with HTTPS. Everything else stays on the private Docker network.
- Volumes: postgres data and engine journal
- Backups: daily, copied off the server, with a tested restore
- CI: GitHub Actions runs tests and builds images
- Monitoring: Prometheus and Grafana, added at the deployment step
- Secrets only in .env, never in git
- No Kubernetes, Kafka or microservices

## Build order
1. Authentication, frontend and Docker  <- CURRENT
2. Fix engine money bugs: settlement, cancel refunds, negative or zero quantity, overflow, self-trade refund. Add tests.
3. Engine journal and gRPC server
4. Orders and balances in the backend
5. WebSocket and the real trading page
6. Production server, backups, monitoring

## How to work
- Do only the current step. Do not start later steps.
- Show a short plan before big changes. Work on a git branch.
- Write tests, run them and show the real output.
- Keep code simple. Explain new concepts to me in simple Arabic.
