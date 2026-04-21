#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP

#include <algorithm>
#include <iostream>
#include <map>
#include <queue>
#include <list>
#include <vector>
using Price = long long;

enum Type {BUY, SELL};

struct order
{
    Price price;
    Type type;
    int quantity;
    long id;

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
};


#endif