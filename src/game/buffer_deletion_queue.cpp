#include "buffer_deletion_queue.hpp"
#include "utils/frame_profiler.hpp"
#include "utils/scoped_timer.hpp"

namespace vox {

BufferDeletionQueue::BufferDeletionQueue(VoxDevice& device, uint32_t maxFramesInFlight)
    : device(device) {
    frameQueues.resize(maxFramesInFlight);
}

BufferDeletionQueue::~BufferDeletionQueue() {
    // Ensure all buffers are deleted when the deletion queue is destroyed.
    for (uint32_t i = 0; i < frameQueues.size(); ++i) {
        flush(i);
    }
}

void BufferDeletionQueue::push(uint32_t frameIndex, std::unique_ptr<VoxBuffer> buffer) {
    if (frameIndex < frameQueues.size()) {
        frameQueues[frameIndex].push_back(std::move(buffer));
    }
}

void BufferDeletionQueue::flush(uint32_t frameIndex) {
    if (frameIndex < frameQueues.size()) {
        auto& frameQueue = frameQueues[frameIndex];
        // Delete buffers by popping from the queue
        // VoxBuffers will automatically release their resources when the unique_ptr is destroyed.
        while (!frameQueue.empty()) {
            frameQueue.pop_front();
        }
    }
}

void BufferDeletionQueue::flushProfiled(uint32_t frameIndex, FrameProfiler& frameProfiler) {
    if (frameIndex < frameQueues.size()) {
        auto& frameQueue = frameQueues[frameIndex];
        // Delete buffers by popping from the queue
        // VoxBuffers will automatically release their resources when the unique_ptr is destroyed.
        while (!frameQueue.empty()) {
            ScopedTimer timer(frameProfiler, ProfileStage::BufferDeletionPerElem);
            frameQueue.pop_front();
        }
    }
}

void BufferDeletionQueue::flushTimeConstrained(uint32_t frameIndex, FrameProfiler& frameProfiler) {
    if (frameIndex < frameQueues.size()) {
        auto& frameQueue = frameQueues[frameIndex];
        if (frameQueue.empty()) return;

        // Time-constrained deletion aims to delete as many buffers as possible within a fixed time budget.
        const double maxTimeMs = 1.0;
        const auto startTime = std::chrono::steady_clock::now();

        // FIXME! Deleting only some buffers can lead to buffers stacking up if they are continuously added faster than deleted.
        // We really shouldnt be allocating/freeing buffers every frame like this; ideally, we would reuse buffers to avoid this overhead.
        while (!frameQueue.empty()) {
            // Ensure we do not exceed the time budget for this frame
            const auto currentTime = std::chrono::steady_clock::now();
            const double elapsedTimeMs = std::chrono::duration<double, std::milli>(currentTime - startTime).count();
            if (elapsedTimeMs >= maxTimeMs) break;
            ScopedTimer timer(frameProfiler, ProfileStage::BufferDeletionPerElem);
            frameQueue.pop_front();
        }
    }
}

} // namespace vox
