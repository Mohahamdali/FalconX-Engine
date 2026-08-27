#include "order_book.hpp"

order::order(Price p, Type t, int q, long i, long long account_id)
    : price(p),
      type(t),
      quantity(q),
      id(i),
      rem_quantity(q),
      status(UNFILLED),
      account_id(account_id)
{
}

Trade::Trade(long long b,
             long long s,
             long long buyer_account,
             long long seller_account,
             Price p,
             int q)
    : buy_order_id(b),
      sell_order_id(s),
      buyer_account_id(buyer_account),
      seller_account_id(seller_account),
      price(p),
      quantity(q)
{
}

void OrderBook::add(const order& o)
{
    if (o.type == BUY)
        bids[o.price].push_back(o);
    else
        asks[o.price].push_back(o);
}

bool OrderBook::cancel_order(long long id, Type type, std::vector<order>& order_history)
{
    if (type == BUY)
    {
        for (auto it = bids.begin(); it != bids.end(); ++it)
        {
            auto &list = it->second;
            for (auto order_it = list.begin(); order_it != list.end(); ++order_it)
            {
                if (order_it ->id == id)
                {
                    order_it->status = CANCELLED;
                    order_history.push_back(*order_it);
                    list.erase(order_it);
                    if (list.empty())
                        bids.erase(it);
                    return true;
                }
            }
        }
        return false;
    }
    for (auto it = asks.begin(); it != asks.end(); ++it)
    {
        auto &list = it ->second;
        for (auto order_it = list.begin(); order_it != list.end(); ++order_it)
        {
            if (order_it ->id == id)
            {
                order_it->status = CANCELLED;
                order_history.push_back(*order_it);
                list.erase(order_it);
                if(list.empty())
                    asks.erase(it);
                return true;
            }
        }
    }
    return false;

}
void OrderBook::print()
{
    std::cout << "\n=== ORDER BOOK DEBUG ===\n";
    std::cout << "\nBIDS:\n";
    for (const auto& [price, list] : bids)
    {
        std::cout << price << " -> " << list.size() << " orders\n";
    }

    std::cout << "\nASKS:\n";
    for (const auto& [price, list] : asks)
    {
        std::cout << price << " -> " << list.size() << " orders\n";
    }
}