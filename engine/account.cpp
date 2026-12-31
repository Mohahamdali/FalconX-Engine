#include "account.hpp"

Account::Account(long long id, long long cash, const std::map<std::string, long long>& start_coins)
    : id(id),
      available_cash(cash),
      reserved_cash(0)
{
    for (const auto& [symbol, quantity] : start_coins)
        coins[symbol].available = quantity;
}

Holding Account::coin(const std::string& symbol) const
{
    auto it = coins.find(symbol);
    return it == coins.end() ? Holding{} : it->second;
}

bool Account::reserve_cash(long long amount)
{
    if (amount < 0 || available_cash < amount)
        return false;
    available_cash -= amount;
    reserved_cash  += amount;
    return true;
}

bool Account::reserve_coin(const std::string& symbol, long long amount)
{
    if (amount < 0 || coin(symbol).available < amount)
        return false;
    coins[symbol].available -= amount;
    coins[symbol].reserved  += amount;
    return true;
}

bool Account::release_cash(long long amount)
{
    if (amount < 0 || reserved_cash < amount)
        return false;
    reserved_cash  -= amount;
    available_cash += amount;
    return true;
}

bool Account::release_coin(const std::string& symbol, long long amount)
{
    if (amount < 0 || coin(symbol).reserved < amount)
        return false;
    coins[symbol].reserved  -= amount;
    coins[symbol].available += amount;
    return true;
}

bool Account::settle_buy(const std::string& symbol, long long reserved, long long cost, long long quantity)
{
    if (cost < 0 || quantity < 0 || cost > reserved || reserved_cash < reserved)
        return false;
    reserved_cash  -= reserved;
    available_cash += reserved - cost;
    coins[symbol].available += quantity;
    return true;
}

bool Account::settle_sell(const std::string& symbol, long long quantity, long long proceeds)
{
    if (quantity < 0 || proceeds < 0 || coin(symbol).reserved < quantity)
        return false;
    coins[symbol].reserved -= quantity;
    available_cash += proceeds;
    return true;
}
