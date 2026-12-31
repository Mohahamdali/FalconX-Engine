#include "engine_server.hpp"
#include <exception>
#include <iostream>
#include <memory>

int main(int argc, char** argv)
{
    const std::string address = argc > 1 ? argv[1] : "127.0.0.1:50051";
    const std::string journal_file = argc > 2 ? argv[2] : "engine.journal";
    try
    {
        EngineServer engine("trades.log", journal_file);

        grpc::ServerBuilder builder;
        builder.AddListeningPort(address, grpc::InsecureServerCredentials());
        builder.RegisterService(&engine);
        builder.AddChannelArgument(GRPC_ARG_ALLOW_REUSEPORT, 0);

        std::unique_ptr<grpc::Server> server = builder.BuildAndStart();
        if (!server)
        {
            std::cerr << "cannot listen on " << address << std::endl;
            return 1;
        }
        std::cout << "engine is listening on " << address << std::endl;
        server->Wait();
    }
    catch (const std::exception& problem)
    {
        std::cerr << problem.what() << std::endl;
        return 1;
    }
}
