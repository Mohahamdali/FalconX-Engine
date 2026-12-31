#include "journal.hpp"
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <sys/file.h>
#include <unistd.h>

static std::runtime_error problem(const std::string& path, const std::string& what)
{
    return std::runtime_error("journal " + path + ": " + what);
}

static std::string checksum(const std::string& text)
{
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char letter : text)
    {
        hash ^= letter;
        hash *= 1099511628211ULL;
    }
    char result[17];
    std::snprintf(result, sizeof(result), "%016llx", static_cast<unsigned long long>(hash));
    return result;
}

static bool write_all(int fd, const std::string& text)
{
    size_t done = 0;
    while (done < text.size())
    {
        const ssize_t count = write(fd, text.data() + done, text.size() - done);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            return false;
        done += count;
    }
    return true;
}

static bool sync_folder_of(const std::string& path)
{
    const size_t slash = path.rfind('/');
    const std::string folder = slash == std::string::npos ? "." : path.substr(0, slash + 1);
    const int fd = open(folder.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0)
        return false;
    const bool ok = fsync(fd) == 0;
    close(fd);
    return ok;
}

Journal::Journal(const std::string& path)
    : path(path)
{
    fd = open(path.c_str(), O_RDWR | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
    if (fd < 0)
        throw problem(path, std::strerror(errno));
    if (flock(fd, LOCK_EX | LOCK_NB) != 0)
    {
        close(fd);
        throw problem(path, "another engine is using it");
    }
    if (!sync_folder_of(path))
    {
        close(fd);
        throw problem(path, "cannot save its folder to disk");
    }
}

Journal::~Journal()
{
    close(fd);
}

std::vector<std::string> Journal::load()
{
    std::string text;
    char buffer[65536];
    ssize_t count;
    lseek(fd, 0, SEEK_SET);
    while ((count = read(fd, buffer, sizeof(buffer))) != 0)
    {
        if (count > 0)
            text.append(buffer, count);
        else if (errno != EINTR)
            throw problem(path, std::strerror(errno));
    }

    std::vector<std::string> commands;
    last_number = 0;
    size_t start = 0;
    size_t end;
    while ((end = text.find('\n', start)) != std::string::npos)
    {
        const std::string line = text.substr(start, end - start);
        const std::string number = std::to_string(last_number + 1) + " ";
        const std::string body = line.size() > 17 ? line.substr(17) : "";
        if (line != checksum(body) + " " + body || body.compare(0, number.size(), number) != 0)
            throw problem(path, "line " + std::to_string(last_number + 1) + " is damaged");
        commands.push_back(body.substr(number.size()));
        ++last_number;
        start = end + 1;
    }

    if (start < text.size() && (ftruncate(fd, start) != 0 || fsync(fd) != 0))
        throw problem(path, "cannot remove the unfinished last line");
    return commands;
}

void Journal::append(const std::string& command)
{
    if (broken)
        throw problem(path, "stopped after a write error, restart the engine");
    const std::string body = std::to_string(last_number + 1) + " " + command;
    if (!write_all(fd, checksum(body) + " " + body + "\n") || fsync(fd) != 0)
    {
        broken = true;
        throw problem(path, std::string("cannot write: ") + std::strerror(errno));
    }
    ++last_number;
}
