#pragma once
#include <string>
#include <vector>

class Journal
{
    public:
        explicit Journal(const std::string& path);
        ~Journal();
        Journal(const Journal&) = delete;
        Journal& operator=(const Journal&) = delete;

        std::vector<std::string> load();
        void append(const std::string& command);
    private:
        std::string path;
        int fd = -1;
        long long last_number = 0;
        bool broken = false;
};
