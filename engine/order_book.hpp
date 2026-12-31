#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP

#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <list>
#include <unordered_map>
#include <vector>

using Price = long long;
using Quantity = long long;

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
    Quantity quantity;
    long long id;
    Quantity rem_quantity;
    OrderStatus status;
    long long account_id;
    order(Price p, Type t, Quantity q, long long i, long long account_id);
};

enum class CancelError
{
    NONE,
    ORDER_NOT_FOUND,
    NOT_ORDER_OWNER
};

struct Trade
{
    long long buy_order_id;
    long long sell_order_id;

    long long buyer_account_id;
    long long seller_account_id;

    Price price;
    Quantity quantity;
    Trade(long long b,
          long long s,
          long long buyer_account,
          long long seller_account,
          Price p,
          Quantity q);

};

class OrderBook
{
    public:
        std::map<Price, std::list<order>, std::greater<Price>> bids;
        std::map<Price, std::list<order>> asks;
        std::unordered_map<long long, std::list<order>::iterator> index;

        OrderBook() = default;
        OrderBook(const OrderBook&) = delete;
        OrderBook& operator=(const OrderBook&) = delete;

        void add(const order& o);
        void print();
        CancelError cancel_order(long long account_id, long long id, std::vector<order>& order_history);
};

#endif