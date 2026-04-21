#include "order_book.hpp"
#include <math.h>
#include "matching_engine.hpp"

MatchingEngine::MatchingEngine()
    : logger("trades.log")
{}
void MatchingEngine::match_buy (order& o, OrderBook& book, std::vector<Trade>& trades)
{
    auto &asks = book.asks;

    for (auto it = asks.begin(); it != asks.end() &&  o.quantity > 0;)
    {
        if (it ->first > o.price)
            break;
        auto &list = it -> second;
        while (!list.empty() && o.quantity > 0)
        {
            auto &sell = list.front();
            int qnty = std::min(sell.quantity, o.quantity);
            trades.emplace_back(o.id, sell.id,it ->first , qnty);
            logger.log(
                "TRADE buy=" + std::to_string(o.id) +
                " sell=" + std::to_string(sell.id) +
                " price=" + std::to_string(it->first) +
                " qty=" + std::to_string(qnty)
            );
            o.quantity -= qnty;
            sell.quantity -= qnty;
            if (sell.quantity == 0)
                list.pop_front();
        }
        if (list.empty())
            it = asks.erase(it);
        else 
            ++it;
    }
}

void MatchingEngine::match_sell(order& o, OrderBook& book, std::vector<Trade>& trades)
{
    auto& bids = book.bids;

    for (auto it = bids.begin(); it != bids.end() && o.quantity > 0; )
    {
        if (it->first < o.price)
            break;
        auto& list = it->second;
        while (!list.empty() && o.quantity > 0)
        {
            auto& buy = list.front();

            int qnty = std::min(o.quantity, buy.quantity);

            trades.emplace_back(buy.id, o.id, it->first, qnty);
          logger.log(
            "TRADE buy=" + std::to_string(buy.id) +
            " sell=" + std::to_string(o.id) +
            " price=" + std::to_string(it->first) +
            " qty=" + std::to_string(qnty)
            );
            o.quantity -= qnty;
            buy.quantity -= qnty;

            if (buy.quantity == 0)
                list.pop_front();
        }

        if (list.empty())
            it = bids.erase(it);
        else
            ++it;
    }
}
void MatchingEngine::match(order& o, OrderBook& book, std::vector<Trade>& trades)
{
    if (o.type == BUY)
        match_buy(o, book, trades);
    else
        match_sell(o, book, trades);
}