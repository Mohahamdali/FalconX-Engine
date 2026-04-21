#pragma once
#include "order_book.hpp"
#include <vector>
#include <algorithm>
#include <iostream>
#include <map>
#include <queue>
#include <list>
#include "logger.hpp"
class MatchingEngine 
{
    public:
        MatchingEngine();
        void match(order& o, OrderBook& book, std::vector<Trade>& trades);
    private:
        Logger logger;
        void match_buy(order& o, OrderBook& book, std::vector<Trade>& trades);
        void match_sell(order& o, OrderBook& book, std::vector<Trade>& trades);
};