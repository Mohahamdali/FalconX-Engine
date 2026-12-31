#include "order_book.hpp"
#include <math.h>
#include "matching_engine.hpp"

MatchingEngine::MatchingEngine(const std::string& log_file)
    : logger(log_file)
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
            if (sell.account_id  == o.account_id)
            {
                o.status = CANCELLED;
                return;
            }
            Quantity qnty = std::min(sell.rem_quantity, o.rem_quantity);

           trades.emplace_back(
                o.id,              
                sell.id,           
                o.account_id,      
                sell.account_id,   
                it->first,         
                qnty
            );
            std::ostringstream log;
            log << std::left
                << "TRADE | "
                << "BUY_ORDER="  << std::setw(6) << o.id
                << " BUYER="     << std::setw(6) << o.account_id
                << " SELL_ORDER=" << std::setw(6) << sell.id
                << " SELLER="     << std::setw(6) << sell.account_id
                << " PRICE="      << std::setw(8) << it->first
                << " QTY="        << qnty;

            if (log_trades)
                logger.log(log.str());
            o.rem_quantity -= qnty;
            sell.rem_quantity -= qnty;
            if (sell.rem_quantity == 0)
            {
                sell.status = FILLED;
                order_history.push_back(sell);
                book.index.erase(sell.id);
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
            if(buy.account_id == o.account_id)
            {
                o.status = CANCELLED;
                return ;
            }
            Quantity qnty =
                std::min(o.rem_quantity, buy.rem_quantity);

            trades.emplace_back(
                buy.id,            
                o.id,               
                buy.account_id,    
                o.account_id,     
                it->first,         
                qnty
            );
            std::ostringstream log;

            log << std::left
                << "TRADE | "
                << "BUY_ORDER="   << std::setw(6) << buy.id
                << " BUYER="      << std::setw(6) << buy.account_id
                << " SELL_ORDER=" << std::setw(6) << o.id
                << " SELLER="     << std::setw(6) << o.account_id
                << " PRICE="      << std::setw(8) << it->first
                << " QTY="        << qnty;

            if (log_trades)
                logger.log(log.str());
            o.rem_quantity -= qnty; 
            buy.rem_quantity -= qnty;

            if (buy.rem_quantity == 0)
            {
                buy.status = FILLED;
                order_history.push_back(buy);
                book.index.erase(buy.id);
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

