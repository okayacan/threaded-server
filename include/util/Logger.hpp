#pragma once
#include <string>
#include <iostream>
#include <mutex>

namespace util {

class Logger {
public:
    enum class Level { Debug, Info, Warn, Error };

    static Logger& instance();

    void log(Level level, const std::string& msg);

private:
    Logger() = default;
    std::mutex m_mutex;
};

} // namespace util
