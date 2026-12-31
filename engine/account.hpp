#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include <map>
#include <string>

struct Holding
{
    long long available = 0;
    long long reserved = 0;
};

struct Account
{
    long long id;

    long long available_cash;
    long long reserved_cash;

    std::map<std::string, Holding> coins;

    Account(long long id, long long cash, const std::map<std::string, long long>& start_coins);
    Holding coin(const std::string& symbol) const;
    bool reserve_cash(long long amount);
    bool reserve_coin(const std::string& symbol, long long amount);
    bool release_cash(long long amount);
    bool release_coin(const std::string& symbol, long long amount);
    bool settle_buy(const std::string& symbol, long long reserved, long long cost, long long quantity);
    bool settle_sell(const std::string& symbol, long long quantity, long long proceeds);
};

#endif
