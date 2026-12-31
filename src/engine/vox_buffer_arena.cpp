#include "vox_buffer_arena.hpp"

#include <cassert>
#include <iostream>

namespace vox {

VoxBufferArena::VoxBufferArena(VoxDevice& device, VkDeviceSize arenaSizeBytes, VkDeviceSize elementAlignment, VkBufferUsageFlags bufferUsage, uint32_t maxFramesInFlight)
    : device(device), arenaSize(arenaSizeBytes), elementAlignment(elementAlignment) {
    
    // Ensure alignment is a power of 2
    // This is a requirement for VMA virtual allocations
    if ((elementAlignment & (elementAlignment - 1)) != 0) {
        throw std::invalid_argument("VoxBufferArena: Element alignment must be a power of 2 (elementAlignment=" + std::to_string(elementAlignment) + ")");
    }

    slicesToDelete.resize(maxFramesInFlight);
    // Create the buffer for the arena
    buffer = std::make_unique<VoxBuffer>(
        device,
        1,
        arenaSizeBytes,
        bufferUsage,
        VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE
    );
    // Create the virtual block for the arena
    VmaVirtualBlockCreateInfo blockCreateInfo = {};
    blockCreateInfo.size = arenaSizeBytes;
    vmaCreateVirtualBlock(&blockCreateInfo, &virtualBlock);
}

VoxBufferArena::~VoxBufferArena() {
    // Clean up the virtual block here
    // No need to clean up the deferred frees as clear handles that
    vmaClearVirtualBlock(virtualBlock);
    vmaDestroyVirtualBlock(virtualBlock);
    // VoxBuffer should destroy on its own
}

VoxBufferArenaSlice VoxBufferArena::allocate(VkDeviceSize sizeBytes) {
    // Ensure the requested size is valid
    if (sizeBytes == 0 || sizeBytes > arenaSize) {
        std::cout << "VoxBufferArena: Invalid allocation size " << sizeBytes << std::endl;
        VoxBufferArenaSlice slice;
        slice.allocation = VK_NULL_HANDLE;
        slice.offset = 0;
        slice.size = 0;
        return slice;
    }

    VoxBufferArenaSlice slice;
    VmaVirtualAllocationCreateInfo allocCreateInfo = {};
    allocCreateInfo.size = sizeBytes;
    allocCreateInfo.alignment = elementAlignment;
    VkResult res = vmaVirtualAllocate(virtualBlock, &allocCreateInfo, &slice.allocation, &slice.offset);
    // Ensure we did not run out of memory
    if (res == VK_ERROR_OUT_OF_DEVICE_MEMORY || res == VK_ERROR_OUT_OF_HOST_MEMORY) {
        // FIXME: We should handle out-of-memory more gracefully, possibly by freeing some allocations or expanding the arena.
        std::cout << "VoxBufferArena: Out of memory when allocating virtual block of size " << sizeBytes << ". Stopping" << std::endl;
        slice.allocation = VK_NULL_HANDLE;
        slice.offset = 0;
        slice.size = 0;
        return slice;
    }
    // Ensure the allocation was successful
    if (res != VK_SUCCESS) {
        slice.allocation = VK_NULL_HANDLE;
        slice.offset = 0;
        slice.size = 0;
        std::cout << "VoxBufferArena: Failed to allocate virtual block of size " << sizeBytes << std::endl;
        return slice;
    }
    // Ensure the slice offset is aligned to the element alignment
    if (slice.offset % elementAlignment != 0) {
        throw std::runtime_error(
            "VoxBufferArena: allocated offset is not aligned to elementAlignment"
        );
    }

    slice.size = sizeBytes;
    return slice;
}

void VoxBufferArena::deferFree(VoxBufferArenaSlice slice, uint32_t currentFrameIndex) {
    slicesToDelete[currentFrameIndex].push_back(slice);
}

void VoxBufferArena::flushFrees(uint32_t currentFrameIndex) {
    auto& queue = slicesToDelete[currentFrameIndex];
    while (!queue.empty()) {
        VoxBufferArenaSlice slice = queue.front();
        queue.pop_front();
        if (slice.allocation != VK_NULL_HANDLE) {
            vmaVirtualFree(virtualBlock, slice.allocation);
        }
    }
}

} // namespace vox