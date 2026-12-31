#pragma once

#include "vox_buffer.hpp"

#include <vulkan/vulkan.h>

#include <deque>
#include <memory>
#include <vector>

namespace vox {

struct VoxBufferArenaSlice {
    VmaVirtualAllocation allocation = VK_NULL_HANDLE;
    VkDeviceSize offset = 0;
    VkDeviceSize size = 0;
};

class VoxBufferArena {
public:
    VoxBufferArena(VoxDevice& device, VkDeviceSize arenaSizeBytes, VkDeviceSize elementAlignment, VkBufferUsageFlags bufferUsage, uint32_t maxFramesInFlight);
    ~VoxBufferArena();

    // Remove copy constructor and assignment operator to prevent copying
    VoxBufferArena(const VoxBufferArena&) = delete;
    VoxBufferArena& operator=(const VoxBufferArena&) = delete;

    /// Allocates a slice of the arena with the given size. Returns a VoxBufferArenaSlice representing the allocation.
    VoxBufferArenaSlice allocate(VkDeviceSize size);
    /// Frees the given slice at a later time, deferring the actual free operation.
    void deferFree(VoxBufferArenaSlice slice, uint32_t currentFrameIndex);
    /// Flushes all deferred frees for the given frame index, actually freeing the slices.
    void flushFrees(uint32_t currentFrameIndex);

    VoxBuffer& getBuffer() { return *buffer; }

private:
    VoxDevice& device;
    std::unique_ptr<VoxBuffer> buffer;
    VkDeviceSize arenaSize;
    VkDeviceSize elementAlignment;
    VmaVirtualBlock virtualBlock;
    // Queues of slices to delete for each frame in flight. Slices are deferred for deletion until it is safe to do so.
    std::vector<std::deque<VoxBufferArenaSlice>> slicesToDelete;
};

} // namespace vox
