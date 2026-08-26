#include "order_book.hpp"
#include <math.h>
#include "matching_engine.hpp"

MatchingEngine::MatchingEngine()
    : logger("trades.log")
{}

void MatchingEngine::match_buy(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history)
{
    auto& asks = book.asks;

    for (auto it = asks.begin();
         it != asks.end() && o.rem_quantity > 0;)
    {
        if (it->first > o.price)
            break;

        auto& list = it->second;

        while (!list.empty() && o.rem_quantity > 0)
        {
            auto& sell = list.front();
            int qnty = std::min(sell.rem_quantity, o.rem_quantity);

            trades.emplace_back(
                o.id,
                sell.id,
                it->first,
                qnty
            );
            logger.log(
                "TRADE buy=" + std::to_string(o.id) +
                " sell=" + std::to_string(sell.id) +
                " price=" + std::to_string(it->first) +
                " qty=" + std::to_string(qnty)
            );
            o.rem_quantity -= qnty;
            sell.rem_quantity -= qnty;
            if (sell.rem_quantity == 0)
            {
                sell.status = FILLED;
                order_history.push_back(sell);
                list.pop_front();
            }
            else
                sell.status = PARTIALLY_FILLED;
            if (o.rem_quantity == 0)
                o.status = FILLED;
            else
                o.status = PARTIALLY_FILLED;
        }
        if (list.empty())
            it = asks.erase(it);
        else
            ++it;
    }
}
void MatchingEngine::match_sell(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history)
{
    auto& bids = book.bids;

    for (auto it = bids.begin();
         it != bids.end() && o.rem_quantity > 0;)
    {
        if (it->first < o.price)
            break;

        auto& list = it->second;

        while (!list.empty() && o.rem_quantity > 0)
        {
            auto& buy = list.front();

            int qnty =
                std::min(o.rem_quantity, buy.rem_quantity);

            trades.emplace_back(
                buy.id,
                o.id,
                it->first,
                qnty
            );

            logger.log(
                "TRADE buy=" + std::to_string(buy.id) +
                " sell=" + std::to_string(o.id) +
                " price=" + std::to_string(it->first) +
                " qty=" + std::to_string(qnty)
            );

            o.rem_quantity -= qnty;
            buy.rem_quantity -= qnty;

            if (buy.rem_quantity == 0)
            {
                buy.status = FILLED;
                order_history.push_back(buy);
                list.pop_front();
            }
            else
                buy.status = PARTIALLY_FILLED;

            if (o.rem_quantity == 0)
                o.status = FILLED;
            else
                o.status = PARTIALLY_FILLED;      
        }

        if (list.empty())
            it = bids.erase(it);
        else
            ++it;
    }
}
void MatchingEngine::match(order& o, OrderBook& book, std::vector<Trade>& trades ,\
        std::vector<order> &order_history)
{
    if (o.type == BUY)
        match_buy(o, book, trades,order_history);
    else
        match_sell(o, book, trades,order_history);
}