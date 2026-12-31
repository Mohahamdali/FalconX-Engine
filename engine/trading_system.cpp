#include "trading_system.hpp"
#include <limits>
#include <stdexcept>

static const long long MAX_AMOUNT = std::numeric_limits<long long>::max();

static void must(bool ok, const char* what)
{
    if (!ok)
        throw std::logic_error(what);
}

TradingSystem::TradingSystem(const std::string& log_file)
    : engine(log_file)
{
}

bool TradingSystem::add_account(long long id,
                                long long cash,
                                long long asset)
{
    if (cash < 0 || asset < 0)
        return false;
    if (cash > MAX_AMOUNT - total_cash || asset > MAX_AMOUNT - total_asset)
        return false;
    if (!accounts.emplace(id, Account(id, cash, asset)).second)
        return false;
    total_cash += cash;
    total_asset += asset;
    return true;
}

const Account* TradingSystem::find_account(long long id) const
{
    auto it = accounts.find(id);
    return it == accounts.end() ? nullptr : &it->second;
}

void TradingSystem::settle(const order& o, const Trade& trade)
{
    const Price reserved_price = (o.type == BUY) ? o.price : trade.price;
    const long long cost = trade.price * trade.quantity;

    Account& buyer = accounts.at(trade.buyer_account_id);
    Account& seller = accounts.at(trade.seller_account_id);
    must(buyer.settle_buy(reserved_price * trade.quantity, cost, trade.quantity),
         "settlement failed for the buyer");
    must(seller.settle_sell(trade.quantity, cost),
         "settlement failed for the seller");
}

void TradingSystem::release_remaining(const order& o)
{
    Account& account = accounts.at(o.account_id);
    if (o.type == BUY)
        must(account.release_cash(o.price * o.rem_quantity), "cash release failed");
    else
        must(account.release_asset(o.rem_quantity), "asset release failed");
}

CancelError TradingSystem::cancel_order(long long account_id, long long id)
{
    const CancelError error = book.cancel_order(account_id, id, order_history);
    if (error == CancelError::NONE)
        release_remaining(order_history.back());
    return error;
}

static OrderResult rejected(OrderError error)
{
    OrderResult result;
    result.error = error;
    return result;
}

OrderResult TradingSystem::process_order(long long account_id, const std::string& client_order_id,
                                         Price price, Type type, Quantity qty)
{
    auto it = accounts.find(account_id);
    if (it == accounts.end())
        return rejected(OrderError::ACCOUNT_NOT_FOUND);
    if (client_order_id.empty())
        return rejected(OrderError::MISSING_CLIENT_ORDER_ID);
    const auto key = std::make_pair(account_id, client_order_id);
    auto previous = accepted_orders.find(key);
    if (previous != accepted_orders.end())
    {
        OrderResult result = previous->second;
        result.duplicate = true;
        return result;
    }
    if (price <= 0)
        return rejected(OrderError::INVALID_PRICE);
    if (qty <= 0)
        return rejected(OrderError::INVALID_QUANTITY);
    if (price > MAX_AMOUNT / qty)
        return rejected(OrderError::ORDER_TOO_LARGE);

    Account& account = it->second;
    if (type == BUY && !account.reserve_cash(price * qty))
        return rejected(OrderError::INSUFFICIENT_CASH);
    if (type == SELL && !account.reserve_asset(qty))
        return rejected(OrderError::INSUFFICIENT_ASSET);

    order o = {price, type, qty, next_id++, account_id};

    const size_t first_new_trade = trades.size();
    engine.match(o, book, trades, order_history);
    for (size_t i = first_new_trade; i < trades.size(); ++i)
        settle(o, trades[i]);

    if (o.status == CANCELLED)
    {
        release_remaining(o);
        order_history.push_back(o);
    }
    else if (o.rem_quantity > 0)
        book.add(o);
    else
        order_history.push_back(o);

    OrderResult result;
    result.order_id = o.id;
    result.status = o.status;
    result.filled = o.quantity - o.rem_quantity;
    accepted_orders[key] = result;
    return result;
}

const char* error_to_string(OrderError error)
{
    switch (error)
    {
        case OrderError::NONE:
            return "NONE";
        case OrderError::ACCOUNT_NOT_FOUND:
            return "ACCOUNT_NOT_FOUND";
        case OrderError::MISSING_CLIENT_ORDER_ID:
            return "MISSING_CLIENT_ORDER_ID";
        case OrderError::INVALID_PRICE:
            return "INVALID_PRICE";
        case OrderError::INVALID_QUANTITY:
            return "INVALID_QUANTITY";
        case OrderError::ORDER_TOO_LARGE:
            return "ORDER_TOO_LARGE";
        case OrderError::INSUFFICIENT_CASH:
            return "INSUFFICIENT_CASH";
        case OrderError::INSUFFICIENT_ASSET:
            return "INSUFFICIENT_ASSET";
    }
    return "UNKNOWN";
}

const char* status_to_string(OrderStatus status)
{
    switch (status)
    {
        case UNFILLED:
            return "UNFILLED";
        case PARTIALLY_FILLED:
            return "PARTIALLY_FILLED";
        case FILLED:
            return "FILLED";
        case CANCELLED:
            return "CANCELLED";
    }

    return "UNKNOWN";
}
void TradingSystem::print_order_history() const
{
    std::cout << "\n=== ORDER HISTORY ===\n";

    for (const auto& o : order_history)
    {
        std::cout
            << "id=" << o.id
            << " price=" << o.price
            << " original=" << o.quantity
            << " remaining=" << o.rem_quantity
            << " filled=" << o.quantity - o.rem_quantity
            << " status=" << status_to_string(o.status)
            << "\n";
    }
}
