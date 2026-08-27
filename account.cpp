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
    if (available_cash >= amount)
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
    if (available_asset >= amount)
    {
        available_asset -=amount;
        reserved_asset += amount;
        return true;
    }
    return false;
}

void Account::release_cash(long long amount)
{
    if (reserved_cash >= amount)
    {
        reserved_cash -= amount;
        available_cash += amount;
    }
    return ;
}

void Account::release_asset(long long amount)
{
    if (reserved_asset >= amount)
    {
        reserved_asset -= amount;
        available_asset +=amount;
    }
    return ;
}