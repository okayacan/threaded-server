#include "core/ThreadPool.hpp"
#include "util/Logger.hpp"

namespace core {

ThreadPool::ThreadPool() = default;

ThreadPool::~ThreadPool() {
    stop();
}

void ThreadPool::start(std::size_t threadCount) {
    m_shutdown.store(false);
    m_workers.reserve(threadCount);
    for (std::size_t i = 0; i < threadCount; ++i) {
        m_workers.emplace_back([this]() { this->workerLoop(); });
    }
}

void ThreadPool::submit(std::function<void()> job) {
    if (m_shutdown.load()) {
        return;
    }
    m_queue.push(std::move(job));
}

void ThreadPool::stop() {
    bool expected = false;
    if (!m_shutdown.compare_exchange_strong(expected, true)) {
        // already shutting down
        return;
    }

    // wake workers until queue drains
    // popBlocking() checks m_shutdown flag
    // We just join all workers.
    for (auto& t : m_workers) {
        if (t.joinable()) t.join();
    }
    m_workers.clear();

    // purge leftover jobs (best effort)
    m_queue.drain();
}

void ThreadPool::workerLoop() {
    while (true) {
        bool shut = m_shutdown.load();
        auto jobOpt = m_queue.popBlocking(shut);
        if (!jobOpt.has_value()) {
            // shutdown and queue empty
            break;
        }
        auto job = std::move(jobOpt.value());
        try {
            job();
        } catch (...) {
            util::Logger::instance().log(util::Logger::Level::Error,
                "Worker thread caught exception in job");
        }
    }
}

} // namespace core
