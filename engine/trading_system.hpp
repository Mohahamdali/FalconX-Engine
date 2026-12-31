#pragma once
#include "order_book.hpp"
#include "matching_engine.hpp"
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "account.hpp"
#include <unordered_map>

enum class OrderError
{
    NONE,
    ACCOUNT_NOT_FOUND,
    MISSING_CLIENT_ORDER_ID,
    INVALID_PRICE,
    INVALID_QUANTITY,
    ORDER_TOO_LARGE,
    INSUFFICIENT_CASH,
    INSUFFICIENT_ASSET
};

struct OrderResult
{
    OrderError error = OrderError::NONE;
    long long order_id = 0;
    OrderStatus status = UNFILLED;
    Quantity filled = 0;
    bool duplicate = false;
};

const char* error_to_string(OrderError error);
const char* status_to_string(OrderStatus status);

class TradingSystem
{
    public:
        explicit TradingSystem(const std::string& log_file = "trades.log");
        OrderResult process_order(long long account_id, const std::string& client_order_id,
                                  Price price, Type type, Quantity qty);
        void print_order_history() const;
        CancelError cancel_order(long long account_id, long long id);
        bool add_account(long long id, long long cash, long long asset);
        const Account* find_account(long long id) const;
    private:
        void settle(const order& o, const Trade& trade);
        void release_remaining(const order& o);

        OrderBook book;
        MatchingEngine engine;
        std::vector<Trade> trades;
        std::vector<order> order_history;
        std::unordered_map<long long,Account> accounts;
        std::map<std::pair<long long, std::string>, OrderResult> accepted_orders;
        long long total_cash = 0;
        long long total_asset = 0;
        long long next_id = 1;
};
