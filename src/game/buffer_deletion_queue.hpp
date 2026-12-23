#pragma once

#include "../engine/vox_buffer.hpp"
#include "../engine/vox_device.hpp"
#include "utils/frame_profiler.hpp"

#include <vulkan/vulkan.h>

#include <memory>
#include <deque>
#include <vector>

namespace vox {

/**
 * A queue for managing Vulkan buffer deletions.
 * Buffers added to this queue will be deleted when flush() is called.
 * This is useful for deferring buffer deletions to a safe point in the rendering loop.
 */
class BufferDeletionQueue {
public:
    BufferDeletionQueue(VoxDevice& device, uint32_t maxFramesInFlight);
    ~BufferDeletionQueue();

    // Delete copy constructor and copy assignment operator to prevent copying
    BufferDeletionQueue(const BufferDeletionQueue&) = delete;
    BufferDeletionQueue& operator=(const BufferDeletionQueue&) = delete;

    void push(uint32_t frameIndex, std::unique_ptr<VoxBuffer> buffer);
    void flush(uint32_t frameIndex);
    void flushProfiled(uint32_t frameIndex, FrameProfiler& frameProfiler);
    void flushTimeConstrained(uint32_t frameIndex, FrameProfiler& frameProfiler);
private:
    VoxDevice& device;
    // Each frame has its own queue of buffers to delete.
    // This allows safe deletion of buffers that may still be in use by the GPU.
    std::vector<std::deque<std::unique_ptr<VoxBuffer>>> frameQueues;
};

} // namespace vox