#pragma once
#include "net/TcpSocket.hpp"
#include "core/ThreadPool.hpp"
#include "util/Logger.hpp"

#include <thread>
#include <atomic>
#include <string>
#include <memory>
#include <vector>

namespace server {

class WorkerSession : public std::enable_shared_from_this<WorkerSession> {
public:
    WorkerSession(net::TcpSocket sock, core::ThreadPool& pool);
    ~WorkerSession();

    void start();              // spawn reader thread
    void stop();               // request stop (called by server shutdown)
    bool isAlive() const;

private:
    net::TcpSocket m_sock;
    core::ThreadPool& m_pool;

    std::thread m_thread;
    std::atomic<bool> m_running{false};

    void sessionLoop();
    std::string handleRequestLine(const std::string& line);
    static bool parseTwoInts(const std::string& s, long& a, long& b);
};

} // namespace server
