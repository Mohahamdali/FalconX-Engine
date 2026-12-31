#include "account.hpp"

Account::Account(long long id, long long cash, long long asset)
    : id(id),
      available_cash(cash),
      reserved_cash(0),
      available_asset(asset),
      reserved_asset(0)
{
}

bool Account::reserve_cash(long long amount)
{
    if (amount >= 0 && available_cash >= amount)
    {
        available_cash -= amount;
        reserved_cash  += amount;
        return true;
    }
    else
        return false;
}

bool Account::reserve_asset(long long amount)
{
    if (amount >= 0 && available_asset >= amount)
    {
        available_asset -=amount;
        reserved_asset += amount;
        return true;
    }
    return false;
}

bool Account::release_cash(long long amount)
{
    if (amount < 0 || reserved_cash < amount)
        return false;
    reserved_cash  -= amount;
    available_cash += amount;
    return true;
}

bool Account::release_asset(long long amount)
{
    if (amount < 0 || reserved_asset < amount)
        return false;
    reserved_asset  -= amount;
    available_asset += amount;
    return true;
}

bool Account::settle_buy(long long reserved, long long cost, long long quantity)
{
    if (cost < 0 || quantity < 0 || cost > reserved || reserved_cash < reserved)
        return false;
    reserved_cash   -= reserved;
    available_cash  += reserved - cost;
    available_asset += quantity;
    return true;
}

bool Account::settle_sell(long long quantity, long long proceeds)
{
    if (quantity < 0 || proceeds < 0 || reserved_asset < quantity)
        return false;
    reserved_asset -= quantity;
    available_cash += proceeds;
    return true;
}
