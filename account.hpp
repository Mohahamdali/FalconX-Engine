#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include "order_book.hpp"
#include <vector>
#include <algorithm>
#include <iostream>
#include <map>
#include <queue>
#include <list>
#include "logger.hpp"

struct Account
{
    long long id;

    long long available_cash;
    long long reserved_cash;

    long long available_asset;
    long long reserved_asset;
    Account(long long id, long long cash, long long asset);
    bool reserve_cash(long long amount);
    bool reserve_asset(long long amount);
    void release_cash(long long amount);
    void release_asset(long long amount);

};




#endif