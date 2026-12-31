#include "engine_server.hpp"
#include <exception>
#include <iostream>

static const size_t HISTORY_SIZE = 100;

EngineServer::EngineServer(const std::string& log_file, const std::string& journal_file)
    : system(log_file, journal_file)
{
}

static grpc::Status cannot_save(const std::exception& problem)
{
    std::cerr << problem.what() << std::endl;
    return grpc::Status(grpc::StatusCode::UNAVAILABLE, "the engine cannot save");
}

static void copy_order(const OrderRecord& record, falconx::Order* order)
{
    order->set_id(record.id);
    order->set_symbol(record.symbol);
    order->set_side(record.type == BUY ? falconx::BUY : falconx::SELL);
    order->set_price(record.price);
    order->set_quantity(record.quantity);
    order->set_filled(record.filled);
    order->set_value(record.value);
    order->set_status(status_to_string(record.status));
    order->set_placed_at(record.placed_at);
}

grpc::Status EngineServer::CreateAccount(grpc::ServerContext*,
                                         const falconx::CreateAccountRequest* request,
                                         falconx::CreateAccountReply* reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    try
    {
        Coins coins;
        for (const auto& coin : request->coins())
            coins[coin.symbol()] = coin.available();
        reply->set_created(system.add_account(request->account_id(), request->cash(), coins));
    }
    catch (const std::exception& problem)
    {
        return cannot_save(problem);
    }
    return grpc::Status::OK;
}

grpc::Status EngineServer::GetBalance(grpc::ServerContext*,
                                      const falconx::GetBalanceRequest* request,
                                      falconx::Balance* reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    const Account* account = system.find_account(request->account_id());
    if (!account)
        return grpc::Status(grpc::StatusCode::NOT_FOUND, "account not found");
    reply->set_available_cash(account->available_cash);
    reply->set_reserved_cash(account->reserved_cash);
    for (const auto& [symbol, holding] : account->coins)
    {
        falconx::Coin* coin = reply->add_coins();
        coin->set_symbol(symbol);
        coin->set_available(holding.available);
        coin->set_reserved(holding.reserved);
    }
    return grpc::Status::OK;
}

grpc::Status EngineServer::PlaceOrder(grpc::ServerContext*,
                                      const falconx::PlaceOrderRequest* request,
                                      falconx::PlaceOrderReply* reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    try
    {
        const OrderResult result = system.process_order({
            request->account_id(),
            request->client_order_id(),
            request->symbol(),
            request->side() == falconx::BUY ? BUY : SELL,
            request->price(),
            request->quantity(),
            request->immediate()
        });
        if (result.error != OrderError::NONE)
        {
            reply->set_error(error_to_string(result.error));
            return grpc::Status::OK;
        }
        reply->set_duplicate(result.duplicate);
        copy_order(system.find_order(result.order_id), reply->mutable_order());
    }
    catch (const std::exception& problem)
    {
        return cannot_save(problem);
    }
    return grpc::Status::OK;
}

grpc::Status EngineServer::CancelOrder(grpc::ServerContext*,
                                       const falconx::CancelOrderRequest* request,
                                       falconx::CancelOrderReply* reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    try
    {
        const CancelError error = system.cancel_order(request->account_id(), request->order_id());
        if (error != CancelError::NONE)
            reply->set_error(error_to_string(error));
    }
    catch (const std::exception& problem)
    {
        return cannot_save(problem);
    }
    return grpc::Status::OK;
}

grpc::Status EngineServer::GetOrders(grpc::ServerContext*,
                                     const falconx::GetOrdersRequest* request,
                                     falconx::Orders* reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    const auto orders = request->only_open()
        ? system.open_orders(request->account_id())
        : system.latest_orders(request->account_id(), HISTORY_SIZE);
    for (const OrderRecord& record : orders)
        copy_order(record, reply->add_orders());
    return grpc::Status::OK;
}
