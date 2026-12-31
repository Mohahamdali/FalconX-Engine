#pragma once
#include "engine.grpc.pb.h"
#include "trading_system.hpp"
#include <grpcpp/grpcpp.h>
#include <mutex>
#include <string>

class EngineServer : public falconx::Engine::Service
{
    public:
        explicit EngineServer(const std::string& log_file, const std::string& journal_file);

        grpc::Status CreateAccount(grpc::ServerContext* context,
                                   const falconx::CreateAccountRequest* request,
                                   falconx::CreateAccountReply* reply) override;
        grpc::Status GetBalance(grpc::ServerContext* context,
                                const falconx::GetBalanceRequest* request,
                                falconx::Balance* reply) override;
        grpc::Status PlaceOrder(grpc::ServerContext* context,
                                const falconx::PlaceOrderRequest* request,
                                falconx::PlaceOrderReply* reply) override;
        grpc::Status CancelOrder(grpc::ServerContext* context,
                                 const falconx::CancelOrderRequest* request,
                                 falconx::CancelOrderReply* reply) override;
        grpc::Status GetOrders(grpc::ServerContext* context,
                               const falconx::GetOrdersRequest* request,
                               falconx::Orders* reply) override;
    private:
        std::mutex mutex;
        TradingSystem system;
};
