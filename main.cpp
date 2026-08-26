#include <iostream>
#include "trading_system.hpp"


int main()
{
    TradingSystem system;

    system.process_order(100, BUY, 5);
    system.process_order(99, BUY, 5);
    system.process_order(99, SELL, 5);
    system.process_order(99, SELL,5);
    // system.process_order(98, SELL, 5);
    system.print_order_history();
}