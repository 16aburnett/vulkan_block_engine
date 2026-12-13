#pragma once

#include "vox_device.hpp"

#include <memory>
#include <string>

namespace vox {

class VoxTexture {
public:
    VoxTexture(VoxDevice& device, const unsigned char* pixels, int width, int height, int channels, int layerCount = 1, bool isArray = false);
    ~VoxTexture();
    VoxTexture(const VoxTexture&) = delete;
    VoxTexture& operator=(const VoxTexture&) = delete;
    static std::unique_ptr<VoxTexture> loadFromFile(VoxDevice& device, const std::string& filename);
    static std::unique_ptr<VoxTexture> create2DTextureArrayFromTextureAtlas(VoxDevice& device, const std::string& textureAtlasFilename, int tileSize);
    VkDescriptorImageInfo descriptorInfo();
private:
    VoxDevice& device;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory imageMemory = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    // This Texture class can represent both 2D textures and 2D texture arrays
    // Note: even layerCount == 1 can be an array so use this flag to differentiate
    bool isArray = false;
};

} // namespace vox