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
    double cash;
    double asset;
    Account(long id, double cash, double asset);
};




#endif;