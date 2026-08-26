#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP

#include <algorithm>
#include <iostream>
#include <map>
#include <list>
#include <vector>
using Price = long long;

enum Type {BUY, SELL};


enum OrderStatus
{
    UNFILLED,
    PARTIALLY_FILLED,
    FILLED,
    CANCELLED
};

struct order
{
    Price price;
    Type type;
    int quantity;
    long id;
    int rem_quantity;
    OrderStatus status;
    long account_id;
    order(Price p, Type t, int q, long i);
};

struct Trade
{
    long buy_id;
    long sell_id;
    Price price;
    int qty;
    Trade(long b, long s, Price p, int q);
};




class OrderBook
{
    public:
        std::map<Price, std::list<order>, std::greater<Price>> bids;
        std::map<Price, std::list<order>> asks;
        void add(const order& o);
        void print();
        bool cancel_order(long long id, Type type, std::vector<order>& order_history);
};


#endif