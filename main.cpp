#include <iostream>
#include <map>



#include <iostream>
#include "order_book.hpp"

int main()
{
    OrderBook ob;

    ob.add_order(100.0, BUY, 5);
    ob.add_order(100.0, BUY, 3);
    ob.add_order(99.0, BUY, 2);

    ob.add_order(101.0, SELL, 4);
    ob.add_order(102.0, SELL, 1);
    ob.add_order(101.0, SELL, 2);

    // Print order book
    ob.print();

    return 0;
}