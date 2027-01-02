#pragma once

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace vox {

class WorkerPool {
public:
    /// Constructs a worker pool with the specified number of threads
    /// @param numThreads The number of worker threads to create
    WorkerPool(uint32_t numThreads);
    ~WorkerPool();

    // Delete copy constructor and copy assignment operator
    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    /// Enqueues a job to be executed by the worker pool
    /// @param job The job to be executed
    void enqueue(std::function<void()> job);
    /// Enqueues a batch of jobs to be executed by the worker pool
    /// Use this when you have a lot of jobs to enqueue at once to avoid repeatedly locking the job queue
    /// @param batchOfJobs The batch of jobs to be executed
    void enqueueBatch(std::vector<std::function<void()>>& batchOfJobs);

private:
    std::vector<std::jthread> m_workers;
    std::queue<std::function<void()>> m_jobs;
    std::mutex m_mutex;
    std::condition_variable m_conditionVariable;
    bool m_isStopped = false;
};

} // namespace vox