#pragma once
#include "order_book.hpp"
#include "matching_engine.hpp"
#include <vector>
#include "account.hpp"

class TradingSystem
{
    public:
        void process_order(Price price, Type type,int qty);
        void print_order_history();
        bool cancel_order(long long id, Type type);
    private:
        OrderBook book;
        MatchingEngine engine;
        std::vector<Trade> trades;
        std::vector<order> order_history;
        std::vector<Account> accounts;
        long next_id = 1;
    
};