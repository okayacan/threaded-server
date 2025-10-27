#include "server/RequestServer.hpp"
#include "util/Logger.hpp"
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace server {

RequestServer::RequestServer(const std::string& bindAddress,
                             unsigned short port,
                             std::size_t workerThreads)
    : m_listener(bindAddress, port)
{
    m_pool.start(workerThreads);
}

RequestServer::~RequestServer() {
    stop();
}

void RequestServer::start() {
    util::Logger::instance().log(util::Logger::Level::Info,
        "Server listening...");

    m_running.store(true);

    acceptLoop();

    util::Logger::instance().log(util::Logger::Level::Info,
        "Server exiting accept loop");
}

void RequestServer::stop() {
    bool expected = true;
    if (!m_running.compare_exchange_strong(expected, false)) {
        // already stopped
        return;
    }

    // close listener so acceptLoop breaks
    m_listener.close();

    // stop all sessions
    {
        std::lock_guard<std::mutex> lock(m_sessionsMutex);
        for (auto& s : m_sessions) {
            s->stop();
        }
        m_sessions.clear();
    }

    // stop worker threads
    m_pool.stop();
}

void RequestServer::cleanupSessionsNoLock() {
    // remove any sessions that are no longer alive
    m_sessions.erase(
        std::remove_if(m_sessions.begin(), m_sessions.end(),
            [](const std::shared_ptr<WorkerSession>& s){
                return !s->isAlive();
            }),
        m_sessions.end()
    );
}

void RequestServer::acceptLoop() {
    while (m_running.load()) {
        // non-blocking accept
        auto maybeSock = m_listener.accept();
        if (maybeSock.has_value()) {
            net::TcpSocket sock = std::move(*maybeSock);

            auto session = std::make_shared<WorkerSession>(
                std::move(sock),
                m_pool
            );
            session->start();

            {
                std::lock_guard<std::mutex> lock(m_sessionsMutex);
                m_sessions.push_back(session);
                cleanupSessionsNoLock();
            }

            util::Logger::instance().log(util::Logger::Level::Info,
                "Accepted new client fd=" + std::to_string(session->isAlive() ? session->isAlive() : 0));
        } else {
            // no pending connection right now
#ifdef _WIN32
            Sleep(10);
#else
            usleep(10 * 1000);
#endif
        }
    }
}

} // namespace server
