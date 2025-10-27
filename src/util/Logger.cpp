#include "util/Logger.hpp"
#include <chrono>
#include <iomanip>
#include <sstream>
#include <ctime>

namespace util {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::log(Level level, const std::string& msg) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto now = std::chrono::system_clock::now();
    auto t_c = std::chrono::system_clock::to_time_t(now);

    std::ostringstream oss;
#ifdef _WIN32
    tm localTm;
    localtime_s(&localTm, &t_c);
    oss << std::put_time(&localTm, "%F %T");
#else
    oss << std::put_time(std::localtime(&t_c), "%F %T");
#endif

    const char* lvlStr = nullptr;
    switch (level) {
        case Level::Debug: lvlStr = "DEBUG"; break;
        case Level::Info:  lvlStr = "INFO";  break;
        case Level::Warn:  lvlStr = "WARN";  break;
        case Level::Error: lvlStr = "ERROR"; break;
    }

    std::cerr << "[" << oss.str() << "][" << lvlStr << "] " << msg << "\n";
}

} // namespace util
