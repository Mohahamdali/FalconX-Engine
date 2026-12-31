#pragma once
#include <fstream>
#include <string>
#include <ctime>
#include <sstream>
#include <iomanip>


class Logger
{
private:
    std::ofstream file;

    std::string timestamp()
    {
        std::time_t now = std::time(nullptr);
        char buf[64];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        return std::string(buf);
    }

public:
    Logger(const std::string& filename)
    {
        file.open(filename, std::ios::app);
    }

    void log(const std::string& msg)
    {
        file << "[" << timestamp() << "] " << msg << "\n";
    }

    ~Logger()
    {
        if (file.is_open())
            file.close();
    }
};