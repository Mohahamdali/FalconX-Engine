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
        explicit MatchingEngine(const std::string& log_file);
        void match(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history);
        bool log_trades = true;
    private:
        Logger logger;
        void match_buy(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history);
        void match_sell(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history);
};