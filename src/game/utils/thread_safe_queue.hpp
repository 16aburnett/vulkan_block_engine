#pragma once
#include <queue>
#include <mutex>

template <typename T>
class ThreadSafeQueue {
public:
    /// Push an item into the queue
    /// @param value The item to be added to the queue.
    void push(T value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push(std::move(value));
    }

    /// Drains all items from the queue and returns them as a new queue
    /// @note Use this to gather all the queued items at once since it avoids repeatedly locking
    // and unlocking the mutex for each item.
    /// @return A queue containing all items that were in the thread-safe queue.
    std::queue<T> drain() {
        std::queue<T> drainedQueue;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            // Note: swap should be a fast operation since it only swaps internal pointers of the queues
            std::swap(drainedQueue, m_queue);
        }
        return drainedQueue;
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    bool m_stopped = false;
};
