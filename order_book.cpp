#include "order_book.hpp"


//this its order book implemtation
OrderBook::OrderBook() : next_id(1){}
void OrderBook::add_order(double p, Type t, int quantity)
{
    if (t == BUY)
    {
        // int leftover = match_buy(p, quantity);
        // if (leftover > 0)
            int leftover = quantity;
            bids[p].emplace(p, t, leftover, next_id++);
    }
    else 
    {
        int leftover = match_sell(p,quantity);
        if (leftover > 0)
            asks[p].emplace(p, t, quantity, next_id++);
        
    }
}


void OrderBook::print()
{
    std::cout << "BIDS:" << std::endl;
    print_side(bids);

    std::cout << "ASKS:" << std::endl;
    print_side(asks);
}