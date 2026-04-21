#pragma once
#include "order_book.hpp"
#include "matching_engine.hpp"
#include <vector>

class TradingSystem
{
    public:
        void process_order(Price price, Type type,int qty);
        void print_book();
    private:
        OrderBook book;
        MatchingEngine engine;
        std::vector<Trade> trades;
        long next_id = 1;
};