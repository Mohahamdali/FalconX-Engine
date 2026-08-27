#include "trading_system.hpp"



bool TradingSystem::cancel_order(long long id, Type type)
{
    return book.cancel_order(id, type,order_history);
}

void TradingSystem::add_account(long long id,
                                long long cash,
                                long long asset)
{
    accounts.emplace(id, Account(id, cash, asset));
}
void TradingSystem::process_order(long long account_id,Price price, Type type, int  qty) 
{
    std::unordered_map<long long,Account>::iterator it = accounts.find(account_id);
    if (it == accounts.end())
    {
        std::cout << "Account not found\n";
        return;
    }
    Account &account = it ->second;
    
    if (type == BUY)
    {
        long long required_cash = price * qty;
        if (!account.reserve_cash(required_cash))
        {
            std::cout << "Insufficient cash\n";
            return;
        } 
    }
    else if (type == SELL)
    {
        if (!account.reserve_asset(qty))
        {
            std::cout << "Insufficient asset\n";
            return;
        }
    }
    order o = {price,type,qty,next_id++,account_id};

    engine.match(o,book,trades,order_history);
    if (o.status == CANCELLED)
    {
        if (type == BUY)
        {
            account.release_cash(price * qty);
        }
        else if (type == SELL)
        {
            account.release_asset(qty);
        }
        std::cout << "Order cancelled: self-trade prevented\n";
        return;
    }
    if (o.rem_quantity > 0)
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