#include <exception>
#include <iostream>
#include "trading_system.hpp"

static void show(const TradingSystem& system, const char* name, const OrderResult& result)
{
    std::cout << name << ": error=" << error_to_string(result.error)
              << " id=" << result.order_id
              << " status=" << status_to_string(result.status)
              << " filled=" << result.filled
              << (result.duplicate ? " (already done before)" : "") << "\n";
    for (long long id = 1; id <= 2; ++id)
    {
        const Account* a = system.find_account(id);
        std::cout << "  account " << id
                  << " cash=" << a->available_cash << " (reserved " << a->reserved_cash << ")"
                  << " BTC=" << a->coin("BTC").available << " (reserved " << a->coin("BTC").reserved << ")\n";
    }
}

int main(int argc, char** argv)
{
    try
    {
        TradingSystem system("trades.log", argc > 1 ? argv[1] : "engine.journal");
        system.add_account(1, 1000, {{"BTC", 10}});
        system.add_account(2, 1000, {{"BTC", 10}});

        show(system, "account 1 buys 1 at 1000", system.process_order({1, "a1", "BTC", BUY, 1000, 1}));
        show(system, "account 2 sells 5 at 50", system.process_order({2, "b1", "BTC", SELL, 50, 5}));

        system.print_order_history();
    }
    catch (const std::exception& problem)
    {
        std::cerr << problem.what() << "\n";
        return 1;
    }
}
