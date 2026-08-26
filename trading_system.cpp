#include "trading_system.hpp"



bool TradingSystem::cancel_order(long long id, Type type)
{
    return book.cancel_order(id, type,order_history);
}


void TradingSystem::process_order(Price price, Type type, int  qty) 
{
    order o = {price,type,qty,next_id++};

    engine.match(o,book,trades,order_history);
    if (o.quantity > 0)
        book.add(o);
    if (o.rem_quantity == 0)
    {
        o.status = FILLED;
        order_history.push_back(o);
    }
}

const char* status_to_string(OrderStatus status)
{
    switch (status)
    {
        case UNFILLED:
            return "UNFILLED";
        case PARTIALLY_FILLED:
            return "PARTIALLY_FILLED";
        case FILLED:
            return "FILLED";
        case CANCELLED:
            return "CANCELLED";
    }

    return "UNKNOWN";
}
void TradingSystem::print_order_history()
{
    std::cout << "\n=== ORDER HISTORY ===\n";

    for (const auto& o : order_history)
    {
        std::cout
            << "id=" << o.id
            << " price=" << o.price
            << " original=" << o.quantity
            << " remaining=" << o.rem_quantity
            << " filled=" << o.quantity - o.rem_quantity
            << " status=" << status_to_string(o.status)
            << "\n";
    }
}