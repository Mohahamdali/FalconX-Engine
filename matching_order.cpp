#include "order_book.hpp"
#include <math.h>

int OrderBook::match_sell(double price, int qnty)
{
    std::cout << "\n=== MATCH SELL START ===\n";
    std::cout << "Incoming SELL price: " << price
              << " qty: " << qnty << "\n";

    while (qnty > 0 && !bids.empty())
    {
        auto it = bids.begin();
        double bid_price = it->first;
        std::cout << "\nChecking BID price: " << bid_price << "\n";
        if (price > bid_price)
        {
            std::cout << "No match possible (SELL price > BID price)\n";
            break;
        }
        auto& q = it->second;
        while (qnty > 0 && !q.empty())
        {
            order& buy_o = q.front();
            int trade_qty = std::min(qnty, buy_o.quantity);

            std::cout << "MATCH FOUND → "
                      << "trade_qty: " << trade_qty
                      << " @ price: " << bid_price
                      << " (buy order id: " << buy_o.id << ")\n";

            qnty -= trade_qty;
            buy_o.quantity -= trade_qty;
            std::cout << "Remaining SELL qty: " << qnty
                      << " | BUY qty left: " << buy_o.quantity << "\n";
            if (buy_o.quantity == 0)
            {
                std::cout << "BUY order filled → removing\n";
                q.pop();
            }
        }
        if (q.empty())
        {
            std::cout << "Price level " << bid_price << " empty → removing\n";
            bids.erase(it);
        }
    }
    std::cout << "=== MATCH SELL END | leftover: " << qnty << " ===\n\n";

    return qnty;
}

int OrderBook::match_buy(double price, int qnty)
{
    std::cout << "\n=== MATCH BUY START ===\n";
    std::cout << "Incoming BUY price: " << price 
              << " qty: " << qnty << "\n";
    while (qnty > 0 && !asks.empty())
    {
        auto it = asks.begin();
        double ask_price = it->first;
        std::cout << "\nChecking ASK price: " << ask_price << "\n";
        if (price < ask_price)
        {
            std::cout << "No match possible (BUY < ASK)\n";
            break;
        }
        auto &q = it->second;
        while (qnty > 0 && !q.empty())
        {
            order &sell_o = q.front();
            int trade_qty = std::min(qnty, sell_o.quantity);
            std::cout << "MATCH FOUND → "
                      << "trade_qty: " << trade_qty
                      << " @ price: " << ask_price
                      << " (sell order id: " << sell_o.id << ")\n";
            qnty -= trade_qty;
            sell_o.quantity -= trade_qty;
            std::cout << "Remaining BUY qty: " << qnty
                      << " | SELL qty left: " << sell_o.quantity << "\n";

            if (sell_o.quantity == 0)
            {
                std::cout << "SELL order filled → removing\n";
                q.pop();
            }
        }
        if (q.empty())
        {
            std::cout << "Price level " << ask_price << " empty → removing\n";
            asks.erase(it);
        }
    }

    std::cout << "=== MATCH BUY END | leftover: " << qnty << " ===\n\n";

    return qnty;
}

