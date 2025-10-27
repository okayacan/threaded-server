#pragma once
#include "core/WorkQueue.hpp"
#include <thread>
#include <vector>
#include <functional>
#include <atomic>

namespace core {

class ThreadPool {
public:
    ThreadPool();
    ~ThreadPool();

    void start(std::size_t threadCount);
    void submit(std::function<void()> job);

    void stop(); // graceful shutdown

private:
    std::vector<std::thread> m_workers;
    WorkQueue<std::function<void()>> m_queue;
    std::atomic<bool> m_shutdown{false};

    void workerLoop();
};

} // namespace core
