#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

namespace core {

template <typename T>
class WorkQueue {
public:
    WorkQueue() = default;

    void push(T item) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_queue.push(std::move(item));
        }
        m_cv.notify_one();
    }

    // Blocks until work is available or shutdown is set.
    std::optional<T> popBlocking(bool& shutdownFlag) {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [&]{
            return shutdownFlag || !m_queue.empty();
        });
        if (shutdownFlag && m_queue.empty()) {
            return std::nullopt;
        }
        T item = std::move(m_queue.front());
        m_queue.pop();
        return item;
    }

    void drain() {
        std::lock_guard<std::mutex> lock(m_mutex);
        while(!m_queue.empty()) m_queue.pop();
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    std::condition_variable m_cv;
};

} // namespace core
