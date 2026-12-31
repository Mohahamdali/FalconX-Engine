#include <iostream>
#include "trading_system.hpp"

static void show(const TradingSystem& system, const char* name, const OrderResult& result)
{
    std::cout << name << ": error=" << error_to_string(result.error)
              << " id=" << result.order_id
              << " status=" << status_to_string(result.status)
              << " filled=" << result.filled << "\n";
    for (long long id = 1; id <= 2; ++id)
    {
        const Account* a = system.find_account(id);
        std::cout << "  account " << id
                  << " cash=" << a->available_cash << " (reserved " << a->reserved_cash << ")"
                  << " asset=" << a->available_asset << " (reserved " << a->reserved_asset << ")\n";
    }
}

int main()
{
    TradingSystem system;
    system.add_account(1, 1000, 10);
    system.add_account(2, 1000, 10);

    show(system, "account 1 buys 1 at 1000", system.process_order(1, "a1", 1000, BUY, 1));
    show(system, "account 2 sells 5 at 50", system.process_order(2, "b1", 50, SELL, 5));

    system.print_order_history();
}
