#include "../engine_server.hpp"
#include "check.hpp"
#include <cstdlib>
#include <memory>
#include <thread>
#include <unistd.h>
#include <vector>

struct RunningServer
{
    EngineServer engine;
    std::unique_ptr<grpc::Server> server;
    std::unique_ptr<falconx::Engine::Stub> client;

    explicit RunningServer(const std::string& journal = "")
        : engine("/dev/null", journal)
    {
        grpc::ServerBuilder builder;
        builder.RegisterService(&engine);
        server = builder.BuildAndStart();
        client = falconx::Engine::NewStub(server->InProcessChannel({}));
    }
    ~RunningServer()
    {
        server->Shutdown();
    }
    bool create(long long id, long long cash, long long btc)
    {
        grpc::ClientContext context;
        falconx::CreateAccountRequest request;
        falconx::CreateAccountReply reply;
        request.set_account_id(id);
        request.set_cash(cash);
        falconx::Coin* coin = request.add_coins();
        coin->set_symbol("BTC");
        coin->set_available(btc);
        CHECK(client->CreateAccount(&context, request, &reply).ok());
        return reply.created();
    }
    falconx::PlaceOrderReply place(long long id, const std::string& client_id, falconx::Side side,
                                   long long price, long long quantity, bool immediate = false)
    {
        grpc::ClientContext context;
        falconx::PlaceOrderRequest request;
        falconx::PlaceOrderReply reply;
        request.set_account_id(id);
        request.set_client_order_id(client_id);
        request.set_symbol("BTC");
        request.set_side(side);
        request.set_price(price);
        request.set_quantity(quantity);
        request.set_immediate(immediate);
        CHECK(client->PlaceOrder(&context, request, &reply).ok());
        return reply;
    }
    std::string cancel(long long id, long long order_id)
    {
        grpc::ClientContext context;
        falconx::CancelOrderRequest request;
        falconx::CancelOrderReply reply;
        request.set_account_id(id);
        request.set_order_id(order_id);
        CHECK(client->CancelOrder(&context, request, &reply).ok());
        return reply.error();
    }
    falconx::Orders orders(long long id, bool only_open)
    {
        grpc::ClientContext context;
        falconx::GetOrdersRequest request;
        falconx::Orders reply;
        request.set_account_id(id);
        request.set_only_open(only_open);
        CHECK(client->GetOrders(&context, request, &reply).ok());
        return reply;
    }
    grpc::Status balance(long long id, falconx::Balance& reply)
    {
        grpc::ClientContext context;
        falconx::GetBalanceRequest request;
        request.set_account_id(id);
        return client->GetBalance(&context, request, &reply);
    }
};

static void test_create_then_ask_the_balance()
{
    RunningServer s;
    falconx::Balance balance;
    CHECK(s.create(1, 1000000, 100));
    CHECK(s.balance(1, balance).ok());
    CHECK(balance.available_cash() == 1000000 && balance.reserved_cash() == 0);
    CHECK(balance.coins_size() == 1 && balance.coins(0).symbol() == "BTC");
    CHECK(balance.coins(0).available() == 100 && balance.coins(0).reserved() == 0);
}

static void test_second_create_changes_nothing()
{
    RunningServer s;
    falconx::Balance balance;
    CHECK(s.create(1, 1000, 10));
    CHECK(!s.create(1, 9999, 99));
    CHECK(!s.create(2, -1, 0));
    CHECK(s.balance(1, balance).ok() && balance.available_cash() == 1000);
}

static void test_unknown_account()
{
    RunningServer s;
    falconx::Balance balance;
    CHECK(s.balance(7, balance).error_code() == grpc::StatusCode::NOT_FOUND);
}

static void test_restart_keeps_the_balance()
{
    std::string folder = "/tmp/falconx-server-XXXXXX";
    CHECK(mkdtemp(&folder[0]) != nullptr);
    const std::string journal = folder + "/engine.journal";
    {
        RunningServer s(journal);
        CHECK(s.create(1, 1000, 10));
    }
    {
        RunningServer s(journal);
        falconx::Balance balance;
        CHECK(s.balance(1, balance).ok() && balance.available_cash() == 1000);
    }
    unlink(journal.c_str());
    rmdir(folder.c_str());
}

static void test_many_clients_at_the_same_time()
{
    RunningServer s;
    std::vector<std::thread> clients;
    std::vector<int> created(8, 0);
    for (int c = 0; c < 8; ++c)
        clients.emplace_back([&, c]() {
            for (int id = 1; id <= 100; ++id)
                created[c] += s.create(id, 1000, 10);
        });
    for (auto& client : clients)
        client.join();
    int total = 0;
    for (int count : created)
        total += count;
    CHECK(total == 100);
}

static void test_trade_and_cancel()
{
    RunningServer s;
    s.create(1, 1000, 0);
    s.create(2, 0, 10);
    const auto sell = s.place(2, "a", falconx::SELL, 100, 5);
    CHECK(sell.error().empty() && sell.order().status() == "UNFILLED" && sell.order().placed_at() > 0);
    const auto buy = s.place(1, "a", falconx::BUY, 120, 2, true);
    CHECK(buy.order().status() == "FILLED" && buy.order().value() == 200 && buy.order().side() == falconx::BUY);
    CHECK(s.place(1, "a", falconx::BUY, 120, 2, true).duplicate());
    CHECK(s.place(1, "b", falconx::BUY, 1000, 2).error() == "INSUFFICIENT_CASH");
    CHECK(s.orders(2, true).orders_size() == 1 && s.orders(2, true).orders(0).filled() == 2);
    CHECK(s.orders(1, true).orders_size() == 0 && s.orders(1, false).orders_size() == 1);
    CHECK(s.cancel(1, sell.order().id()) == "NOT_ORDER_OWNER");
    CHECK(s.cancel(2, sell.order().id()).empty());
    CHECK(s.cancel(2, sell.order().id()) == "ORDER_NOT_FOUND");
    falconx::Balance balance;
    CHECK(s.balance(2, balance).ok() && balance.available_cash() == 200);
    CHECK(balance.coins(0).available() == 8 && balance.coins(0).reserved() == 0);
}

int main()
{
    RUN(test_create_then_ask_the_balance);
    RUN(test_second_create_changes_nothing);
    RUN(test_unknown_account);
    RUN(test_restart_keeps_the_balance);
    RUN(test_many_clients_at_the_same_time);
    RUN(test_trade_and_cancel);
    std::cout << (failures ? "TESTS FAILED\n" : "ALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
