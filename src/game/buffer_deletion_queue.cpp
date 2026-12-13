#include "buffer_deletion_queue.hpp"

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
        // Delete buffers by clearing the vector
        // VoxBuffers will automatically release their resources when the unique_ptr is destroyed.
        frameQueue.clear();
    }
}

} // namespace vox
