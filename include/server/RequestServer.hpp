#pragma once
#include "net/TcpListener.hpp"
#include "server/WorkerSession.hpp"
#include "core/ThreadPool.hpp"
#include "util/Logger.hpp"

#include <vector>
#include <memory>
#include <atomic>
#include <thread>
#include <mutex>

namespace server {

class RequestServer {
public:
    RequestServer(const std::string& bindAddress,
                  unsigned short port,
                  std::size_t workerThreads);
    ~RequestServer();

    void start();   // blocking accept loop
    void stop();    // shutdown

private:
    net::TcpListener m_listener;
    core::ThreadPool m_pool;

    std::vector<std::shared_ptr<WorkerSession>> m_sessions;
    std::mutex m_sessionsMutex;

    std::atomic<bool> m_running{false};

    void acceptLoop();
    void cleanupSessionsNoLock();
};

} // namespace server
