#include "order_book.hpp"



OrderBook::OrderBook() : next_id(1){}




void OrderBook::add_order(double p, Type t, int quantity)
{
    order o = {p,t,quantity,next_id++};
    if (t == BUY)
        bids[p].push(o);
    if (t == SELL)
        asks[p].push(o);
}


void OrderBook::print()
{
    std::cout << "BIDS:" << std::endl;
    print_side(bids);

    std::cout << "ASKS:" << std::endl;
    print_side(asks);
}