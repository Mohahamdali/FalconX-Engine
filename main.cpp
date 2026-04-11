#include <iostream>
#include <map>
#include "order_book.hpp"

int main()
{
    OrderBook ob;
    ob.add_order(100.0, BUY, 1);
    ob.add_order(100.0, BUY, 3);
    ob.add_order(101.0, BUY, 5);

    ob.add_order(101.0, SELL, 4);
    ob.add_order(102.0, SELL, 1);
    ob.add_order(101.0, SELL, 2);
    // ob.print();

    return 0;
}