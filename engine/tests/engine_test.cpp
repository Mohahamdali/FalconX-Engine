#include "../trading_system.hpp"
#include "check.hpp"
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

static const long long MAX = std::numeric_limits<long long>::max();

struct Market
{
    TradingSystem system{"/dev/null"};
    int next = 1;

    Market()
    {
        for (long long id = 1; id <= 3; ++id)
            system.add_account(id, 1000, {{"BTC", 10}});
    }
    OrderResult send(long long account, Type type, Quantity qty, Price price)
    {
        return system.process_order({account, "c" + std::to_string(next++), "BTC", type, price, qty});
    }
    bool has(long long id, long long cash, long long reserved_cash, long long asset, long long reserved_asset)
    {
        const Account* a = system.find_account(id);
        return a->available_cash == cash && a->reserved_cash == reserved_cash
            && a->coin("BTC").available == asset && a->coin("BTC").reserved == reserved_asset;
    }
};

static void test_settlement()
{
    Market m;
    m.send(2, SELL, 2, 100);
    OrderResult r = m.send(1, BUY, 2, 100);
    CHECK(r.status == FILLED && r.filled == 2);
    CHECK(m.has(1, 800, 0, 12, 0));
    CHECK(m.has(2, 1200, 0, 8, 0));
}

static void test_buyer_gets_better_price()
{
    Market m;
    m.send(2, SELL, 1, 100);
    m.send(1, BUY, 1, 110);
    CHECK(m.has(1, 900, 0, 11, 0));
    CHECK(m.has(2, 1100, 0, 9, 0));
}

static void test_seller_gets_resting_buy_price()
{
    Market m;
    m.send(1, BUY, 1, 110);
    m.send(2, SELL, 1, 100);
    CHECK(m.has(1, 890, 0, 11, 0));
    CHECK(m.has(2, 1110, 0, 9, 0));
}

static void test_partial_fill_then_cancel()
{
    Market m;
    OrderResult buy = m.send(1, BUY, 5, 100);
    m.send(2, SELL, 2, 100);
    CHECK(m.has(1, 500, 300, 12, 0));
    CHECK(m.system.cancel_order(1, buy.order_id) == CancelError::NONE);
    CHECK(m.has(1, 800, 0, 12, 0));
    CHECK(m.has(2, 1200, 0, 8, 0));
}

static void test_cancel_refunds()
{
    Market m;
    OrderResult buy = m.send(1, BUY, 5, 100);
    OrderResult sell = m.send(2, SELL, 4, 200);
    CHECK(m.has(1, 500, 500, 10, 0) && m.has(2, 1000, 0, 6, 4));
    CHECK(m.system.cancel_order(1, buy.order_id) == CancelError::NONE);
    CHECK(m.system.cancel_order(2, sell.order_id) == CancelError::NONE);
    CHECK(m.has(1, 1000, 0, 10, 0) && m.has(2, 1000, 0, 10, 0));
    CHECK(m.system.cancel_order(1, buy.order_id) == CancelError::ORDER_NOT_FOUND);
    CHECK(m.has(1, 1000, 0, 10, 0));
}

static void test_cancel_filled_order()
{
    Market m;
    OrderResult sell = m.send(2, SELL, 1, 100);
    OrderResult buy = m.send(1, BUY, 1, 100);
    CHECK(m.system.cancel_order(2, sell.order_id) == CancelError::ORDER_NOT_FOUND);
    CHECK(m.system.cancel_order(1, buy.order_id) == CancelError::ORDER_NOT_FOUND);
}

static void test_only_owner_can_cancel()
{
    Market m;
    OrderResult buy = m.send(1, BUY, 5, 100);
    CHECK(m.system.cancel_order(2, buy.order_id) == CancelError::NOT_ORDER_OWNER);
    CHECK(m.has(1, 500, 500, 10, 0));
    CHECK(m.system.cancel_order(1, buy.order_id) == CancelError::NONE);
}

static void test_invalid_orders_are_rejected()
{
    Market m;
    for (Type type : {BUY, SELL})
    {
        CHECK(m.send(1, type, 0, 100).error == OrderError::INVALID_QUANTITY);
        CHECK(m.send(1, type, -50, 100).error == OrderError::INVALID_QUANTITY);
        CHECK(m.send(1, type, 5, 0).error == OrderError::INVALID_PRICE);
        CHECK(m.send(1, type, 5, -100).error == OrderError::INVALID_PRICE);
        CHECK(m.send(1, type, 4, 1LL << 62).error == OrderError::ORDER_TOO_LARGE);
        CHECK(m.send(1, type, MAX, MAX).error == OrderError::ORDER_TOO_LARGE);
    }
    CHECK(m.send(1, BUY, 11, 100).error == OrderError::INSUFFICIENT_CASH);
    CHECK(m.send(1, SELL, 11, 100).error == OrderError::INSUFFICIENT_ASSET);
    CHECK(m.send(9, BUY, 1, 100).error == OrderError::ACCOUNT_NOT_FOUND);
    CHECK(m.system.process_order({1, "", "BTC", BUY, 100, 1}).error == OrderError::MISSING_CLIENT_ORDER_ID);
    for (const std::string& id : std::vector<std::string>{"two words", "line\n", "caf\xc3\xa9", std::string(65, 'x')})
        CHECK(m.system.process_order({1, id, "BTC", BUY, 100, 1}).error == OrderError::INVALID_CLIENT_ORDER_ID);
    CHECK(m.has(1, 1000, 0, 10, 0));
}

static void test_self_trade_after_partial_fill()
{
    Market m;
    m.send(2, SELL, 1, 100);
    m.send(1, SELL, 1, 110);
    OrderResult r = m.send(1, BUY, 3, 110);
    CHECK(r.status == CANCELLED && r.filled == 1);
    CHECK(m.has(1, 900, 0, 10, 1));
    CHECK(m.has(2, 1100, 0, 9, 0));
}

static void test_self_trade_on_the_sell_side()
{
    Market m;
    m.send(2, BUY, 1, 110);
    m.send(1, BUY, 1, 100);
    OrderResult r = m.send(1, SELL, 3, 100);
    CHECK(r.status == CANCELLED && r.filled == 1);
    CHECK(m.has(1, 1010, 100, 9, 0));
    CHECK(m.has(2, 890, 0, 11, 0));
}

static void test_retry_does_not_create_a_second_order()
{
    Market m;
    OrderResult first = m.system.process_order({1, "same", "BTC", BUY, 100, 2});
    OrderResult retry = m.system.process_order({1, "same", "BTC", BUY, 100, 2});
    CHECK(!first.duplicate && retry.duplicate);
    CHECK(first.order_id == retry.order_id);
    CHECK(m.has(1, 800, 200, 10, 0));
    CHECK(!m.system.process_order({2, "same", "BTC", BUY, 50, 1}).duplicate);
}

static void test_price_then_time_priority()
{
    Market m;
    m.send(1, SELL, 1, 110);
    OrderResult first = m.send(1, SELL, 1, 100);
    m.send(2, SELL, 1, 100);
    CHECK(m.send(3, BUY, 1, 110).filled == 1);
    CHECK(m.system.cancel_order(1, first.order_id) == CancelError::ORDER_NOT_FOUND);
    CHECK(m.has(1, 1100, 0, 8, 1));
    CHECK(m.has(2, 1000, 0, 9, 1));
}

static void test_add_account()
{
    TradingSystem system("/dev/null");
    CHECK(system.add_account(1, 1000, {{"BTC", 10}}));
    CHECK(!system.add_account(1, 5, {{"BTC", 5}}));
    CHECK(!system.add_account(2, -1, {{"BTC", 0}}));
    CHECK(!system.add_account(2, 0, {{"BTC", -1}}));
    CHECK(!system.add_account(2, MAX, {{"BTC", 0}}));
    CHECK(!system.add_account(2, 0, {{"BTC", MAX}}));
    CHECK(system.find_account(1)->available_cash == 1000);
    CHECK(system.find_account(2) == nullptr);
}

static void test_random_orders_keep_totals()
{
    std::mt19937 random(42);
    auto pick = [&](int low, int high) { return std::uniform_int_distribution<int>(low, high)(random); };
    Market m;
    std::vector<std::pair<long long, long long>> orders;
    int traded = 0, cancelled = 0, self_trades = 0;

    auto totals_ok = [&]() {
        long long cash = 0, asset = 0;
        for (long long id = 1; id <= 3; ++id)
        {
            const Account* a = m.system.find_account(id);
            if (a->available_cash < 0 || a->reserved_cash < 0 || a->coin("BTC").available < 0 || a->coin("BTC").reserved < 0)
                return false;
            cash += a->available_cash + a->reserved_cash;
            asset += a->coin("BTC").available + a->coin("BTC").reserved;
        }
        return cash == 3000 && asset == 30;
    };

    for (int i = 0; i < 50000; ++i)
    {
        if (!orders.empty() && pick(1, 100) <= 40)
        {
            auto target = orders[pick(0, static_cast<int>(orders.size()) - 1)];
            if (m.system.cancel_order(target.first, target.second) == CancelError::NONE)
                ++cancelled;
        }
        else
        {
            long long account = pick(1, 3);
            OrderResult r = m.send(account, pick(0, 1) ? BUY : SELL, pick(-1, 5), pick(80, 120));
            if (r.error == OrderError::NONE)
                orders.push_back({account, r.order_id});
            traded += r.filled > 0;
            self_trades += r.status == CANCELLED;
        }
        if (!totals_ok())
        {
            CHECK(!"totals changed");
            return;
        }
    }
    CHECK(traded > 100 && cancelled > 100 && self_trades > 100);

    for (auto& target : orders)
        m.system.cancel_order(target.first, target.second);
    for (long long id = 1; id <= 3; ++id)
    {
        CHECK(m.system.find_account(id)->reserved_cash == 0);
        CHECK(m.system.find_account(id)->coin("BTC").reserved == 0);
    }
    CHECK(totals_ok());
    std::cout << "  (" << traded << " orders traded, " << cancelled << " cancelled, "
              << self_trades << " self-trades stopped)\n";
}

static void test_coins_do_not_mix()
{
    TradingSystem system("/dev/null");
    system.add_account(1, 1000);
    system.add_account(2, 0, {{"BTC", 5}, {"ETH", 5}});
    CHECK(system.process_order({2, "a", "ETH", SELL, 10, 5}).status == UNFILLED);
    CHECK(system.process_order({1, "a", "BTC", BUY, 10, 5}).status == UNFILLED);
    CHECK(system.process_order({1, "b", "ETH", BUY, 10, 2}).status == FILLED);
    CHECK(system.find_account(1)->coin("ETH").available == 2);
    CHECK(system.find_account(1)->coin("BTC").available == 0);
    CHECK(system.find_account(2)->coin("ETH").reserved == 3);
    CHECK(system.find_account(2)->coin("BTC").available == 5);
    CHECK(system.process_order({1, "c", "ETH", SELL, 10, 3}).error == OrderError::INSUFFICIENT_ASSET);
    CHECK(system.process_order({1, "d", "DOGE", BUY, 10, 1}).error == OrderError::INVALID_SYMBOL);
    CHECK(!system.add_account(3, 0, {{"DOGE", 1}}));
}

static void test_immediate_order_never_waits()
{
    Market m;
    m.send(2, SELL, 2, 100);
    OrderResult r = m.system.process_order({1, "now", "BTC", BUY, 110, 5, true});
    CHECK(r.status == CANCELLED && r.filled == 2);
    CHECK(m.has(1, 800, 0, 12, 0));
    r = m.system.process_order({1, "none", "BTC", SELL, 100, 3, true});
    CHECK(r.status == CANCELLED && r.filled == 0);
    CHECK(m.has(1, 800, 0, 12, 0));
    CHECK(m.system.open_orders(1).empty());
}

static void test_order_records()
{
    Market m;
    m.send(2, SELL, 1, 90);
    m.send(2, SELL, 1, 100);
    const long long id = m.send(1, BUY, 5, 100).order_id;
    const OrderRecord& record = m.system.find_order(id);
    CHECK(record.filled == 2 && record.value == 190 && record.status == PARTIALLY_FILLED);
    CHECK(record.placed_at > 0);
    CHECK(m.system.open_orders(1).size() == 1 && m.system.open_orders(2).empty());
    m.send(3, SELL, 3, 100);
    CHECK(record.status == FILLED && record.value == 490 && m.system.open_orders(1).empty());
    CHECK(m.system.latest_orders(2, 10).size() == 2 && m.system.latest_orders(2, 1)[0].price == 100);
    CHECK(m.system.latest_orders(9, 10).empty());
    CHECK(m.system.process_order({1, "c3", "BTC", BUY, 100, 5}).status == FILLED);
}

int main()
{
    RUN(test_settlement);
    RUN(test_buyer_gets_better_price);
    RUN(test_seller_gets_resting_buy_price);
    RUN(test_partial_fill_then_cancel);
    RUN(test_cancel_refunds);
    RUN(test_cancel_filled_order);
    RUN(test_only_owner_can_cancel);
    RUN(test_invalid_orders_are_rejected);
    RUN(test_self_trade_after_partial_fill);
    RUN(test_self_trade_on_the_sell_side);
    RUN(test_retry_does_not_create_a_second_order);
    RUN(test_price_then_time_priority);
    RUN(test_add_account);
    RUN(test_coins_do_not_mix);
    RUN(test_immediate_order_never_waits);
    RUN(test_order_records);
    RUN(test_random_orders_keep_totals);
    std::cout << (failures ? "TESTS FAILED\n" : "ALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
