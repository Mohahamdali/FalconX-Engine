#include <iostream>
#include "trading_system.hpp"



int main()
{
    TradingSystem system;
    system.add_account(1, 1000, 10);
    system.add_account(2,1000,10);

    system.process_order(1,1000, BUY, 1);
    system.process_order(2,50, SELL, 5);

    system.print_order_history();
}