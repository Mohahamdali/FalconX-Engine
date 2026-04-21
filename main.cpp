#include <iostream>
#include "trading_system.hpp"


int main()
{
    TradingSystem system;

    system.process_order(100, BUY, 3);
    system.process_order(99, SELL, 2);
    // system.process_order(98, SELL, 5);

}