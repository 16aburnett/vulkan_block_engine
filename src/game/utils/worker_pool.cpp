#include "worker_pool.hpp"

#ifdef _WIN32
#include <windows.h>
// Exclude rarely-used Windows headers to speed up compilation
#define WIN32_LEAN_AND_MEAN
#endif

namespace vox {

WorkerPool::WorkerPool(uint32_t numThreads) {
    for (size_t i = 0; i < numThreads; ++i) {
        m_workers.emplace_back([this] {
            #ifdef _WIN32
            // Decrease the thread priority to leave resources for the main thread and OS overhead
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            #endif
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

void WorkerPool::enqueueBatch(std::vector<std::function<void()>>& batchOfJobs) {
    // Ensure there are jobs to enqueue
    if (batchOfJobs.empty()) return;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto& job : batchOfJobs) {
            m_jobs.push(std::move(job));
        }
    }

    // Let all workers know there are jobs available
    m_conditionVariable.notify_all();
}

} // namespace vox
