#include "order_book.hpp"

//this its order book implemtation

order::order(Price p, Type t, int q, long i)
    : price(p), type(t), quantity(q), id(i) {}

Trade::Trade(long b, long s, Price p, int q)
    : buy_id(b), sell_id(s), price(p), qty(q) {}

void OrderBook::add(const order& o)
{
    if (o.type == BUY)
        bids[o.price].push_back(o);
    else
        asks[o.price].push_back(o);
}



void OrderBook::print()
{
    std::cout << "\n=== ORDER BOOK DEBUG ===\n";
    std::cout << "\nBIDS:\n";
    for (const auto& [price, list] : bids)
    {
        std::cout << price << " -> " << list.size() << " orders\n";
    }

    std::cout << "\nASKS:\n";
    for (const auto& [price, list] : asks)
    {
        std::cout << price << " -> " << list.size() << " orders\n";
    }
}