#include "trading_system.hpp"




void TradingSystem::process_order(Price price, Type type, int  qty) 
{
    order o = {price,type,qty,next_id++};

    engine.match(o,book,trades);
    if (o.quantity > 0)
        book.add(o);
}

void TradingSystem::print_book()
{
    if (!trades.empty()) 
    {
        std::cout << "Trade happened\n";
    } 
    else 
        std::cout << "No trades yet\n";
    book.print();
}