#include "order_book.hpp"

order::order(Price p, Type t, Quantity q, long long i, long long account_id)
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
             Quantity q)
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
    auto& list = (o.type == BUY) ? bids[o.price] : asks[o.price];
    list.push_back(o);
    index[o.id] = std::prev(list.end());
}

CancelError OrderBook::cancel_order(long long account_id, long long id, std::vector<order>& order_history)
{
    auto found = index.find(id);
    if (found == index.end())
        return CancelError::ORDER_NOT_FOUND;

    auto order_it = found->second;
    if (order_it->account_id != account_id)
        return CancelError::NOT_ORDER_OWNER;

    order_it->status = CANCELLED;
    order_history.push_back(*order_it);

    const Price price = order_it->price;
    const Type type = order_it->type;
    auto& list = (type == BUY) ? bids[price] : asks[price];
    list.erase(order_it);
    index.erase(found);
    if (list.empty())
    {
        if (type == BUY)
            bids.erase(price);
        else
            asks.erase(price);
    }
    return CancelError::NONE;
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
