#pragma once
 
#include "vox_device.hpp"

#include "VMA/vk_mem_alloc.h"
 
namespace vox {
 
class VoxBuffer {
 public:
  VoxBuffer(
      VoxDevice& device,
      VkDeviceSize instanceSize,
      uint32_t instanceCount,
      VkBufferUsageFlags usageFlags,
      VmaMemoryUsage memoryUsage,
      VmaAllocationCreateFlags allocationFlags = 0,
      VkDeviceSize minOffsetAlignment = 1);
  ~VoxBuffer();
 
  VoxBuffer(const VoxBuffer&) = delete;
  VoxBuffer& operator=(const VoxBuffer&) = delete;
 
  VkResult map(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
  void unmap();
 
  void writeToBuffer(void* data, VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
  VkResult flush(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
  VkDescriptorBufferInfo descriptorInfo(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
  VkResult invalidate(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
 
  void writeToIndex(void* data, int index);
  VkResult flushIndex(int index);
  VkDescriptorBufferInfo descriptorInfoForIndex(int index);
  VkResult invalidateIndex(int index);
 
  VkBuffer getBuffer() const { return buffer; }
  void* getMappedMemory() const { return mapped; }
  uint32_t getInstanceCount() const { return instanceCount; }
  VkDeviceSize getInstanceSize() const { return instanceSize; }
  VkDeviceSize getAlignmentSize() const { return alignmentSize; }
  VkBufferUsageFlags getUsageFlags() const { return usageFlags; }
  VmaMemoryUsage getMemoryUsage() const { return memoryUsage; }
  VkDeviceSize getBufferSize() const { return bufferSize; }
 
 private:
  static VkDeviceSize getAlignment(VkDeviceSize instanceSize, VkDeviceSize minOffsetAlignment);
 
  VoxDevice& device;
  void* mapped = nullptr;
  VkBuffer buffer = VK_NULL_HANDLE;
  VmaAllocation allocation = VK_NULL_HANDLE;
 
  VkDeviceSize bufferSize;
  uint32_t instanceCount;
  VkDeviceSize instanceSize;
  VkDeviceSize alignmentSize;
  VkBufferUsageFlags usageFlags;
  VmaMemoryUsage memoryUsage;
};
 
}  // namespace vox
 