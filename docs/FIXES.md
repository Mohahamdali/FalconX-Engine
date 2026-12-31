# FalconX: what was fixed

Fixed on 2026-12-31, on the branch `fix/engine-money-bugs`. What is still open
is in `PROBLEMS.md`.

## 1. Money bugs

The examples use accounts that start with 1000 cash and 10 assets.

| # | Problem | Before | After |
|---|---|---|---|
| 1.1 | Trades did not move money or assets | Buy 2 at 100: the buyer still had 10 assets, the seller still had 1000 cash | Buyer: 800 cash, 12 assets. Seller: 1200 cash, 8 assets |
| 1.1 | No refund for a better price | - | Bid 110, trade at 100: the buyer pays 100 and gets 10 back |
| 1.2 | Cancel gave nothing back | 500 cash stayed reserved | Available cash is 1000 again |
| 1.3 | Negative numbers created cash | Buying -50 gave 6000 cash | Rejected, no balance changes |
| 1.4 | Overflow | A huge order reserved 0 cash | Rejected with `ORDER_TOO_LARGE` |
| 1.5 | Self-trade refunded too much | All 3 units were refunded, but 1 was already bought | Only the 2 units that did not trade are refunded |
| 1.6 | Zero quantity was accepted | Saved as `FILLED` | Rejected with `INVALID_QUANTITY` |

### How each fix works

**1.1 Settlement** (`TradingSystem::settle` in `trading_system.cpp`,
`settle_buy` and `settle_sell` in `account.cpp`).
After matching, the engine goes through the new trades only. For each one, the
cash goes to the seller and the assets go to the buyer. The buyer reserved money
at their own price, so any difference from the real price goes back to them.

**1.2 and 1.5 Refunds** (`TradingSystem::release_remaining`).
Cancel and self-trade now use the same function. It gives back only what did not
trade: `price * rem_quantity` for a buy, `rem_quantity` for a sell. This is
correct because settlement has already used the other part.

**1.3, 1.4 and 1.6 Checks** (start of `process_order`).
Everything is checked before any balance changes. The overflow check is
`price > MAX / qty`. It divides, because multiplying first would already
overflow.

**Release functions** (`account.cpp`).
You wrote the new versions that return `false` when the amount is wrong. I kept
them, removed the old `release_asset` that was still in the file, and updated
`account.hpp`. If one of them ever fails, the engine now stops with an error
instead of continuing with wrong balances.

## 2. Other fixes in the engine

| Problem | Fix |
|---|---|
| Any user could cancel any order | `cancel_order` needs the account id, and answers `NOT_ORDER_OWNER` for someone else's order |
| `process_order` returned nothing | It returns an `OrderResult`: error, order id, status and filled quantity |
| A retry created a second order | Each order needs a `client_order_id`. A retry gets the first answer again, with `duplicate = true` |
| Cancel searched the whole book | The book has an index, so it finds an order by id directly |
| Quantity was an `int`, about 2 billion at most | It is now `long long`, like cash and assets |
| A self-trade order was missing from the history | It is saved as `CANCELLED` |
| `add_account` accepted negative balances and ignored a used id | It returns `false` in both cases |
| Changing a `.hpp` did not rebuild the files that use it | The Makefile tracks this now |

### Functions that changed

```cpp
// before
void process_order(account_id, price, type, qty);
bool cancel_order(id, type);
void add_account(id, cash, asset);

// after
OrderResult process_order(account_id, client_order_id, price, type, qty);
CancelError cancel_order(account_id, id);
bool        add_account(id, cash, asset);
const Account* find_account(id) const;   // new
```

About retries: the engine looks only at the account and the `client_order_id`.
If the same id is sent with a different price or quantity, it still gets the
first answer. Rejected orders are not remembered, so they can be sent again.

## 3. Tests

There were no tests. Now there are 14, in `engine/tests/engine_test.cpp`:

```sh
cd engine && make test
```

- They cover every bug in section 1, the owner check and retries.
- One test does 50,000 random orders and cancels. After each one it checks that
  total cash and total assets did not change and that no balance is negative.
- They run with tools that stop on overflow and memory errors.
- Seven bugs were put back one at a time, and the tests caught every one.

## 4. Project setup

- C++ files are in `engine/`. `frontend/` exists but is empty.
- `docker-compose.yml` starts PostgreSQL, Django and nginx. The old services that used the deleted
  `api/` and `web/` folders were removed from it.
- `docker-compose.test.yml` was removed. It only tested `api/` and `web/`.
- `.env.example` has only the settings in use.
- `README.md` describes the project as it is now.
- `.gitignore` ignores the files that the engine build creates.
