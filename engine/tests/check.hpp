#pragma once
#include <iostream>

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            ++failures; \
            std::cout << "  FAILED line " << __LINE__ << ": " << #condition << "\n"; \
        } \
    } while (0)

#define RUN(test) do { int before = failures; test(); \
        std::cout << (failures == before ? "ok     " : "FAILED ") << #test << "\n"; } while (0)
