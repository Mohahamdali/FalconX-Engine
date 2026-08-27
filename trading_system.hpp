#pragma once
#include "order_book.hpp"
#include "matching_engine.hpp"
#include <vector>
#include "account.hpp"
#include <unordered_map>
class TradingSystem
{
    public:
        void process_order(long long account_id, Price price, Type type, int  qty) ;
        void print_order_history();
        bool cancel_order(long long id, Type type);
        void add_account(long long id, long long cash, long long asset);
    private:
        OrderBook book;
        MatchingEngine engine;
        std::vector<Trade> trades;
        std::vector<order> order_history;
        std::unordered_map<long long,Account> accounts;
        long next_id = 1;
    
};