#include "../trading_system.hpp"
#include "check.hpp"
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

static std::string folder;
static int files = 0;

static std::string new_path()
{
    return folder + "/" + std::to_string(++files) + ".journal";
}

static std::string read_file(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

static void write_file(const std::string& path, const std::string& text)
{
    std::ofstream(path, std::ios::binary) << text;
}

static std::string balances(const TradingSystem& system)
{
    std::string text;
    for (long long id = 1; id <= 3; ++id)
    {
        const Account* a = system.find_account(id);
        if (!a)
            text += "none;";
        else
            text += std::to_string(a->available_cash) + "," + std::to_string(a->reserved_cash) + ","
                  + std::to_string(a->coin("BTC").available) + "," + std::to_string(a->coin("BTC").reserved) + ","
                  + std::to_string(a->coin("ETH").available) + "," + std::to_string(a->coin("ETH").reserved) + ";";
    }
    return text;
}

static bool cannot_open(const std::string& path)
{
    try
    {
        TradingSystem system("/dev/null", path);
    }
    catch (const std::runtime_error&)
    {
        return true;
    }
    return false;
}

static void small_story(TradingSystem& system, std::vector<std::string>* steps = nullptr)
{
    auto step = [&]() { if (steps) steps->push_back(balances(system)); };
    step();
    system.add_account(1, 1000, {{"BTC", 10}}); step();
    system.add_account(2, 1000, {{"BTC", 10}}); step();
    system.process_order({1, "a", "BTC", BUY, 100, 5}); step();
    system.process_order({2, "b", "BTC", SELL, 90, 2}); step();
    system.process_order({2, "c", "BTC", SELL, 90, 99}); step();
    system.cancel_order(1, 1); step();
}

static void test_restart_gives_the_same_state()
{
    const std::string path = new_path();
    std::string before;
    {
        TradingSystem system("/dev/null", path);
        small_story(system);
        system.process_order({1, "open", "BTC", BUY, 50, 4});
        before = balances(system);
    }
    TradingSystem system("/dev/null", path);
    CHECK(balances(system) == before);
    OrderResult retry = system.process_order({1, "open", "BTC", BUY, 50, 4});
    CHECK(retry.duplicate && retry.order_id == 3);
    CHECK(balances(system) == before);
    CHECK(system.process_order({2, "sell", "BTC", SELL, 50, 4}).filled == 4);
}

static void test_restarts_change_nothing_in_a_random_market()
{
    std::mt19937 random(7);
    auto pick = [&](int low, int high) { return std::uniform_int_distribution<int>(low, high)(random); };
    const std::string path = new_path();
    auto restarted = std::make_unique<TradingSystem>("/dev/null", path);
    TradingSystem never_stopped("/dev/null");
    for (long long id = 1; id <= 3; ++id)
    {
        restarted->add_account(id, 100000, {{"BTC", 1000}, {"ETH", 1000}});
        never_stopped.add_account(id, 100000, {{"BTC", 1000}, {"ETH", 1000}});
    }
    int traded = 0;
    for (int i = 0; i < 600; ++i)
    {
        if (i % 25 == 0)
        {
            restarted.reset();
            restarted = std::make_unique<TradingSystem>("/dev/null", path);
        }
        const long long account = pick(1, 3);
        if (pick(1, 100) <= 30)
        {
            const long long id = pick(1, i + 1);
            CHECK(restarted->cancel_order(account, id) == never_stopped.cancel_order(account, id));
        }
        else
        {
            const std::string client_id = "c" + std::to_string(pick(1, 1000));
            const Type type = pick(0, 1) ? BUY : SELL;
            const int price = pick(80, 120), qty = pick(-1, 5);
            const std::string symbol = pick(0, 1) ? "BTC" : "ETH";
            const bool immediate = pick(1, 5) == 1;
            OrderResult a = restarted->process_order({account, client_id, symbol, type, price, qty, immediate});
            OrderResult b = never_stopped.process_order({account, client_id, symbol, type, price, qty, immediate});
            CHECK(a.error == b.error && a.order_id == b.order_id && a.status == b.status
                  && a.filled == b.filled && a.duplicate == b.duplicate);
            traded += a.filled > 0;
        }
        CHECK(balances(*restarted) == balances(never_stopped));
    }
    CHECK(traded > 50);
    std::cout << "  (24 restarts, " << traded << " orders traded)\n";
}

static void test_file_cut_at_every_byte()
{
    const std::string path = new_path();
    std::vector<std::string> steps;
    {
        TradingSystem system("/dev/null", path);
        small_story(system, &steps);
    }
    const std::string text = read_file(path);
    const std::string copy = new_path();
    size_t complete = 0;
    for (size_t size = 0; size <= text.size(); ++size)
    {
        if (size > 0 && text[size - 1] == '\n')
            ++complete;
        write_file(copy, text.substr(0, size));
        {
            TradingSystem system("/dev/null", copy);
            CHECK(balances(system) == steps[complete]);
            system.add_account(3, 7, {{"BTC", 7}});
        }
        TradingSystem again("/dev/null", copy);
        CHECK(again.find_account(3) && again.find_account(3)->available_cash == 7);
    }
    CHECK(complete == 6);
}

static void test_damaged_file_is_refused()
{
    const std::string path = new_path();
    {
        TradingSystem system("/dev/null", path);
        small_story(system);
    }
    const std::string text = read_file(path);
    for (size_t i = 0; i + 1 < text.size(); ++i)
    {
        std::string damaged = text;
        damaged[i] ^= 1;
        write_file(path, damaged);
        CHECK(cannot_open(path));
        CHECK(read_file(path) == damaged);
    }
    const size_t second = text.find('\n') + 1;
    const size_t third = text.find('\n', second) + 1;
    write_file(path, text.substr(0, second) + text.substr(third));
    CHECK(cannot_open(path));
    write_file(path, text.substr(0, third) + text.substr(second));
    CHECK(cannot_open(path));
}

static void test_only_one_engine_for_each_journal()
{
    const std::string path = new_path();
    {
        TradingSystem first("/dev/null", path);
        CHECK(cannot_open(path));
        CHECK(first.add_account(1, 5, {{"BTC", 5}}));
    }
    CHECK(!cannot_open(path));
    CHECK(cannot_open(folder + "/no-such-folder/x.journal"));
}

static void test_command_does_not_run_when_the_disk_is_full()
{
    const std::string path = new_path();
    std::string before;
    {
        TradingSystem system("/dev/null", path);
        small_story(system);
        before = balances(system);

        std::signal(SIGXFSZ, SIG_IGN);
        rlimit old_limit;
        getrlimit(RLIMIT_FSIZE, &old_limit);
        rlimit small = old_limit;
        small.rlim_cur = read_file(path).size() + 10;
        setrlimit(RLIMIT_FSIZE, &small);
        int refused = 0;
        for (int i = 0; i < 2; ++i)
        {
            try { system.process_order({1, "full", "BTC", BUY, 10, 1}); }
            catch (const std::runtime_error&) { ++refused; }
            setrlimit(RLIMIT_FSIZE, &old_limit);
        }
        CHECK(refused == 2);
        CHECK(balances(system) == before);
    }
    TradingSystem system("/dev/null", path);
    CHECK(balances(system) == before);
    CHECK(!system.process_order({1, "full", "BTC", BUY, 10, 1}).duplicate);
}

static void test_killed_engine_keeps_every_answered_order()
{
    std::mt19937 random(11);
    int total = 0;
    for (int round = 0; round < 10; ++round)
    {
        const std::string path = new_path();
        int answers[2];
        CHECK(pipe(answers) == 0);
        const pid_t child = fork();
        if (child == 0)
        {
            close(answers[0]);
            TradingSystem system("/dev/null", path);
            system.add_account(1, 1000000);
            for (int i = 1;; ++i)
            {
                system.process_order({1, "k" + std::to_string(i), "BTC", BUY, 1, 1});
                if (write(answers[1], "x", 1) != 1)
                    _exit(1);
            }
        }
        close(answers[1]);
        const int wanted = 1 + static_cast<int>(random() % 30);
        int answered = 0;
        char letter;
        while (answered < wanted && read(answers[0], &letter, 1) == 1)
            ++answered;
        kill(child, SIGKILL);
        waitpid(child, nullptr, 0);
        while (read(answers[0], &letter, 1) == 1)
            ++answered;
        close(answers[0]);
        CHECK(answered >= wanted);

        TradingSystem system("/dev/null", path);
        const long long reserved = system.find_account(1)->reserved_cash;
        CHECK(reserved == answered || reserved == answered + 1);
        for (int i = 1; i <= answered; ++i)
            CHECK(system.process_order({1, "k" + std::to_string(i), "BTC", BUY, 1, 1}).duplicate);
        total += answered;
    }
    std::cout << "  (killed 10 times, " << total << " answered orders, none lost)\n";
}

static void test_restart_does_not_log_trades_again()
{
    const std::string path = new_path();
    const std::string log = folder + "/trades.log";
    {
        TradingSystem system(log, path);
        small_story(system);
    }
    const std::string before = read_file(log);
    CHECK(!before.empty());
    {
        TradingSystem system(log, path);
    }
    CHECK(read_file(log) == before);
}

static void test_old_accounts_still_open()
{
    const std::string path = new_path();
    write_file(path, "5b66b9437b23c4f0 1 ACCOUNT 1 1000000 100\n");
    TradingSystem system("/dev/null", path);
    CHECK(system.find_account(1)->available_cash == 1000000000000LL);
    CHECK(system.find_account(1)->coins.empty());
}

static void test_opening_twice_writes_once()
{
    const std::string path = new_path();
    TradingSystem system("/dev/null", path);
    CHECK(system.add_account(1, 1000));
    const std::string before = read_file(path);
    CHECK(!system.add_account(1, 1000));
    CHECK(!before.empty() && read_file(path) == before);
}

static void test_order_time_is_kept()
{
    const std::string path = new_path();
    long long placed_at;
    {
        TradingSystem system("/dev/null", path);
        small_story(system);
        placed_at = system.find_order(1).placed_at;
    }
    sleep(1);
    TradingSystem system("/dev/null", path);
    CHECK(placed_at > 0 && system.find_order(1).placed_at == placed_at);
    CHECK(system.find_order(1).status == CANCELLED && system.find_order(1).filled == 2);
}

int main()
{
    folder = access("/dev/shm", W_OK) == 0 ? "/dev/shm" : "/tmp";
    folder += "/falconx-journal-XXXXXX";
    if (!mkdtemp(&folder[0]))
        return 1;
    RUN(test_restart_gives_the_same_state);
    RUN(test_restarts_change_nothing_in_a_random_market);
    RUN(test_file_cut_at_every_byte);
    RUN(test_damaged_file_is_refused);
    RUN(test_only_one_engine_for_each_journal);
    RUN(test_command_does_not_run_when_the_disk_is_full);
    RUN(test_killed_engine_keeps_every_answered_order);
    RUN(test_restart_does_not_log_trades_again);
    RUN(test_old_accounts_still_open);
    RUN(test_opening_twice_writes_once);
    RUN(test_order_time_is_kept);
    for (int i = 1; i <= files; ++i)
        unlink((folder + "/" + std::to_string(i) + ".journal").c_str());
    unlink((folder + "/trades.log").c_str());
    rmdir(folder.c_str());
    std::cout << (failures ? "TESTS FAILED\n" : "ALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
