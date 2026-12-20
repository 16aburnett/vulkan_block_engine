#include "worker_pool.hpp"

namespace vox {

WorkerPool::WorkerPool(uint32_t numThreads) {
    for (size_t i = 0; i < numThreads; ++i) {
        m_workers.emplace_back([this] {
            while (true) {
                // Wait for work and obtain a job from the queue
                std::function<void()> job;
                {
                    std::unique_lock<std::mutex> lock(m_mutex);
                    // Wait until there is work to do or the pool is stopped
                    m_conditionVariable.wait(lock, [this] {
                        return !m_jobs.empty() || m_isStopped;
                    });
                    // Stop if the pool is stopped (dont care if there is remaining work)
                    if (m_isStopped) return;
                    // Grab the next job in the queue
                    job = std::move(m_jobs.front());
                    m_jobs.pop();
                }
                // Job obtained, perform the work
                job();
            }
        });
    }
}

WorkerPool::~WorkerPool() {
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_isStopped = true;
    }
    m_conditionVariable.notify_all();
}

void WorkerPool::enqueue(std::function<void ()> job) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jobs.push(std::move(job));
    }
    // Let one worker know there is a job available
    m_conditionVariable.notify_one();
}

} // namespace vox
