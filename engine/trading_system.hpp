#pragma once
#include "account.hpp"
#include "journal.hpp"
#include "matching_engine.hpp"
#include "order_book.hpp"
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using Coins = std::map<std::string, long long>;

enum class OrderError
{
    NONE,
    ACCOUNT_NOT_FOUND,
    MISSING_CLIENT_ORDER_ID,
    INVALID_CLIENT_ORDER_ID,
    INVALID_SYMBOL,
    INVALID_PRICE,
    INVALID_QUANTITY,
    ORDER_TOO_LARGE,
    INSUFFICIENT_CASH,
    INSUFFICIENT_ASSET
};

struct OrderRequest
{
    long long account_id;
    std::string client_order_id;
    std::string symbol;
    Type type;
    Price price;
    Quantity quantity;
    bool immediate = false;
};

struct OrderRecord
{
    long long id;
    long long account_id;
    std::string symbol;
    Type type;
    Price price;
    Quantity quantity;
    Quantity filled;
    long long value;
    OrderStatus status;
    long long placed_at;

    bool is_open() const;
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
const char* error_to_string(CancelError error);
const char* status_to_string(OrderStatus status);
bool is_known_symbol(const std::string& symbol);

class TradingSystem
{
    public:
        explicit TradingSystem(const std::string& log_file = "trades.log",
                               const std::string& journal_file = "");
        OrderResult process_order(const OrderRequest& request);
        CancelError cancel_order(long long account_id, long long id);
        bool add_account(long long id, long long cash, const Coins& coins = {});
        const Account* find_account(long long id) const;
        const OrderRecord& find_order(long long id) const;
        std::vector<OrderRecord> open_orders(long long account_id) const;
        std::vector<OrderRecord> latest_orders(long long account_id, size_t count) const;
        void print_order_history() const;
    private:
        void replay(const std::string& command);
        void save(const std::string& command);
        OrderResult apply_order(const OrderRequest& request, long long placed_at);
        CancelError apply_cancel(long long account_id, long long id);
        bool apply_account(long long id, long long cash, const Coins& coins);
        void settle(const order& o, const std::string& symbol, const Trade& trade);
        void fill(long long order_id, const Trade& trade);
        void release_remaining(const OrderRecord& record);
        void close(OrderRecord& record, OrderStatus status);

        std::unique_ptr<Journal> journal;
        std::map<std::string, OrderBook> books;
        MatchingEngine engine;
        std::unordered_map<long long, Account> accounts;
        std::map<long long, OrderRecord> orders;
        std::unordered_map<long long, std::vector<long long>> orders_of_account;
        std::unordered_map<long long, std::map<long long, bool>> open_of_account;
        std::map<std::pair<long long, std::string>, long long> accepted_orders;
        long long total_cash = 0;
        Coins total_coins;
        long long next_id = 1;
};
