#include "trading_system.hpp"
#include <algorithm>
#include <ctime>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

static const long long MAX_AMOUNT = std::numeric_limits<long long>::max();
static const std::vector<std::string> SYMBOLS = {"BTC", "ETH", "BNB", "SOL", "LTC"};

static void must(bool ok, const char* what)
{
    if (!ok)
        throw std::logic_error(what);
}

bool is_known_symbol(const std::string& symbol)
{
    return std::find(SYMBOLS.begin(), SYMBOLS.end(), symbol) != SYMBOLS.end();
}

bool OrderRecord::is_open() const
{
    return status == UNFILLED || status == PARTIALLY_FILLED;
}

TradingSystem::TradingSystem(const std::string& log_file, const std::string& journal_file)
    : engine(log_file)
{
    for (const std::string& symbol : SYMBOLS)
        books[symbol];
    if (journal_file.empty())
        return;
    journal = std::make_unique<Journal>(journal_file);
    engine.log_trades = false;
    for (const std::string& command : journal->load())
        replay(command);
    engine.log_trades = true;
}

void TradingSystem::replay(const std::string& command)
{
    std::istringstream words(command);
    std::string kind;
    words >> kind;
    if (kind == "ACCOUNT")
    {
        const long long OLD_CENT = 1000000;
        long long id, cents, old_coin;
        if (words >> id >> cents >> old_coin && cents <= MAX_AMOUNT / OLD_CENT)
        {
            apply_account(id, cents * OLD_CENT, {});
            return;
        }
    }
    else if (kind == "OPEN")
    {
        long long id, cash, quantity;
        std::string symbol;
        Coins coins;
        if (words >> id >> cash)
        {
            while (words >> symbol >> quantity)
                coins[symbol] = quantity;
            apply_account(id, cash, coins);
            return;
        }
    }
    else if (kind == "BUY" || kind == "SELL")
    {
        OrderRequest request;
        long long placed_at;
        request.type = kind == "BUY" ? BUY : SELL;
        if (words >> placed_at >> request.account_id >> request.client_order_id >> request.symbol
                  >> request.price >> request.quantity >> request.immediate)
        {
            apply_order(request, placed_at);
            return;
        }
    }
    else if (kind == "CANCEL")
    {
        long long account_id, id;
        if (words >> account_id >> id)
        {
            apply_cancel(account_id, id);
            return;
        }
    }
    throw std::runtime_error("the journal has an unknown command: " + command);
}

void TradingSystem::save(const std::string& command)
{
    if (journal)
        journal->append(command);
}

bool TradingSystem::add_account(long long id, long long cash, const Coins& coins)
{
    if (accounts.count(id))
        return false;
    std::ostringstream command;
    command << "OPEN " << id << " " << cash;
    for (const auto& [symbol, quantity] : coins)
    {
        if (!is_known_symbol(symbol))
            return false;
        command << " " << symbol << " " << quantity;
    }
    save(command.str());
    return apply_account(id, cash, coins);
}

bool TradingSystem::apply_account(long long id, long long cash, const Coins& coins)
{
    if (accounts.count(id) || cash < 0 || cash > MAX_AMOUNT - total_cash)
        return false;
    for (const auto& [symbol, quantity] : coins)
        if (!is_known_symbol(symbol) || quantity < 0 || quantity > MAX_AMOUNT - total_coins[symbol])
            return false;
    accounts.emplace(id, Account(id, cash, coins));
    total_cash += cash;
    for (const auto& [symbol, quantity] : coins)
        total_coins[symbol] += quantity;
    return true;
}

const Account* TradingSystem::find_account(long long id) const
{
    auto it = accounts.find(id);
    return it == accounts.end() ? nullptr : &it->second;
}

const OrderRecord& TradingSystem::find_order(long long id) const
{
    return orders.at(id);
}

std::vector<OrderRecord> TradingSystem::open_orders(long long account_id) const
{
    std::vector<OrderRecord> result;
    auto found = open_of_account.find(account_id);
    if (found != open_of_account.end())
        for (auto it = found->second.rbegin(); it != found->second.rend(); ++it)
            result.push_back(orders.at(it->first));
    return result;
}

std::vector<OrderRecord> TradingSystem::latest_orders(long long account_id, size_t count) const
{
    std::vector<OrderRecord> result;
    auto found = orders_of_account.find(account_id);
    if (found != orders_of_account.end())
        for (auto it = found->second.rbegin(); it != found->second.rend() && result.size() < count; ++it)
            result.push_back(orders.at(*it));
    return result;
}

void TradingSystem::close(OrderRecord& record, OrderStatus status)
{
    record.status = status;
    open_of_account[record.account_id].erase(record.id);
}

void TradingSystem::fill(long long order_id, const Trade& trade)
{
    OrderRecord& record = orders.at(order_id);
    record.filled += trade.quantity;
    record.value += trade.price * trade.quantity;
    if (record.filled == record.quantity)
        close(record, FILLED);
    else
        record.status = PARTIALLY_FILLED;
}

void TradingSystem::settle(const order& o, const std::string& symbol, const Trade& trade)
{
    const Price reserved_price = (o.type == BUY) ? o.price : trade.price;
    const long long cost = trade.price * trade.quantity;

    Account& buyer = accounts.at(trade.buyer_account_id);
    Account& seller = accounts.at(trade.seller_account_id);
    must(buyer.settle_buy(symbol, reserved_price * trade.quantity, cost, trade.quantity),
         "settlement failed for the buyer");
    must(seller.settle_sell(symbol, trade.quantity, cost),
         "settlement failed for the seller");
    fill(trade.buy_order_id, trade);
    fill(trade.sell_order_id, trade);
}

void TradingSystem::release_remaining(const OrderRecord& record)
{
    Account& account = accounts.at(record.account_id);
    const Quantity remaining = record.quantity - record.filled;
    if (record.type == BUY)
        must(account.release_cash(record.price * remaining), "cash release failed");
    else
        must(account.release_coin(record.symbol, remaining), "coin release failed");
}

CancelError TradingSystem::cancel_order(long long account_id, long long id)
{
    std::ostringstream command;
    command << "CANCEL " << account_id << " " << id;
    save(command.str());
    return apply_cancel(account_id, id);
}

CancelError TradingSystem::apply_cancel(long long account_id, long long id)
{
    auto found = orders.find(id);
    if (found == orders.end() || !found->second.is_open())
        return CancelError::ORDER_NOT_FOUND;

    OrderRecord& record = found->second;
    std::vector<order> removed;
    const CancelError error = books.at(record.symbol).cancel_order(account_id, id, removed);
    if (error == CancelError::NONE)
    {
        release_remaining(record);
        close(record, CANCELLED);
    }
    return error;
}

static OrderResult rejected(OrderError error)
{
    OrderResult result;
    result.error = error;
    return result;
}

static bool is_simple_text(const std::string& text)
{
    return text.size() <= 64
        && std::all_of(text.begin(), text.end(), [](char c) { return c > ' ' && c <= '~'; });
}

OrderResult TradingSystem::process_order(const OrderRequest& request)
{
    if (request.client_order_id.empty())
        return rejected(OrderError::MISSING_CLIENT_ORDER_ID);
    if (!is_simple_text(request.client_order_id))
        return rejected(OrderError::INVALID_CLIENT_ORDER_ID);
    if (!is_known_symbol(request.symbol))
        return rejected(OrderError::INVALID_SYMBOL);

    const long long placed_at = std::time(nullptr);
    std::ostringstream command;
    command << (request.type == BUY ? "BUY " : "SELL ") << placed_at << " " << request.account_id
            << " " << request.client_order_id << " " << request.symbol << " " << request.price
            << " " << request.quantity << " " << request.immediate;
    save(command.str());
    return apply_order(request, placed_at);
}

OrderResult TradingSystem::apply_order(const OrderRequest& request, long long placed_at)
{
    auto it = accounts.find(request.account_id);
    if (it == accounts.end())
        return rejected(OrderError::ACCOUNT_NOT_FOUND);

    const auto key = std::make_pair(request.account_id, request.client_order_id);
    auto previous = accepted_orders.find(key);
    if (previous != accepted_orders.end())
    {
        const OrderRecord& record = orders.at(previous->second);
        return {OrderError::NONE, record.id, record.status, record.filled, true};
    }
    const Price price = request.price;
    const Quantity qty = request.quantity;
    if (price <= 0)
        return rejected(OrderError::INVALID_PRICE);
    if (qty <= 0)
        return rejected(OrderError::INVALID_QUANTITY);
    if (price > MAX_AMOUNT / qty)
        return rejected(OrderError::ORDER_TOO_LARGE);

    Account& account = it->second;
    if (request.type == BUY && !account.reserve_cash(price * qty))
        return rejected(OrderError::INSUFFICIENT_CASH);
    if (request.type == SELL && !account.reserve_coin(request.symbol, qty))
        return rejected(OrderError::INSUFFICIENT_ASSET);

    order o = {price, request.type, qty, next_id++, request.account_id};
    OrderRecord& record = orders.emplace(o.id, OrderRecord{o.id, o.account_id, request.symbol, o.type,
        price, qty, 0, 0, UNFILLED, placed_at}).first->second;
    orders_of_account[o.account_id].push_back(o.id);
    open_of_account[o.account_id][o.id] = true;
    accepted_orders[key] = o.id;

    OrderBook& book = books.at(request.symbol);
    std::vector<Trade> trades;
    std::vector<order> finished;
    engine.match(o, book, trades, finished);
    for (const Trade& trade : trades)
        settle(o, request.symbol, trade);

    if (o.status == CANCELLED || (request.immediate && o.rem_quantity > 0))
    {
        release_remaining(record);
        close(record, CANCELLED);
    }
    else if (o.rem_quantity > 0)
        book.add(o);

    return {OrderError::NONE, o.id, record.status, record.filled, false};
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
        case OrderError::INVALID_CLIENT_ORDER_ID:
            return "INVALID_CLIENT_ORDER_ID";
        case OrderError::INVALID_SYMBOL:
            return "INVALID_SYMBOL";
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

const char* error_to_string(CancelError error)
{
    switch (error)
    {
        case CancelError::NONE:
            return "NONE";
        case CancelError::ORDER_NOT_FOUND:
            return "ORDER_NOT_FOUND";
        case CancelError::NOT_ORDER_OWNER:
            return "NOT_ORDER_OWNER";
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
    std::cout << "\n=== ORDERS ===\n";

    for (const auto& [id, record] : orders)
    {
        std::cout
            << "id=" << id
            << " " << record.symbol
            << " price=" << record.price
            << " quantity=" << record.quantity
            << " filled=" << record.filled
            << " status=" << status_to_string(record.status)
            << "\n";
    }
}
