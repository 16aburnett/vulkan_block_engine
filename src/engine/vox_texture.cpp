#include "vox_texture.hpp"

#include "vox_buffer.hpp"
#include "vox_device.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>

namespace vox {

VoxTexture::VoxTexture(VoxDevice& device, const unsigned char* pixels, int width, int height, int channels, int layerCount, bool isArray)
    : device(device), isArray(isArray) {
    // Migrate the pixel data to the device
    // First, create a staging buffer and copy the pixel data into it
    VkDeviceSize pixelSize = channels;
    uint32_t pixelCount = width * height * layerCount;
    VoxBuffer stagingBuffer{
        device,
        pixelSize,
        pixelCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    };
    stagingBuffer.map();
    stagingBuffer.writeToBuffer((void*)pixels);

    // Create the image on the device
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = layerCount;
    imageInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkMemoryPropertyFlags memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    device.createImageWithInfo(imageInfo, memoryProperties, image, imageMemory);

    // Transition the image layout to be ready to receive the pixel data
    device.transitionImageLayout(image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layerCount);

    // Migrate the pixels to the device
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.copyBufferToImage(stagingBuffer.getBuffer(), image, width, height, layerCount);

    // Transition the image from the transfer layout to optimal layout for shader access
    device.transitionImageLayout(image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, layerCount);

    // Create the image view for the texture
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = image;
    viewInfo.viewType = isArray ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = layerCount;

    if (vkCreateImageView(device.device(), &viewInfo, nullptr, &imageView) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create texture image view!");
    }

    // Create the sampler for the texture
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.pNext = nullptr;
    // Use nearest filtering since we intend to have a pixelated look for the texture
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = 16;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;

    if (vkCreateSampler(device.device(), &samplerInfo, nullptr, &sampler) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create texture sampler!");
    }
}

VoxTexture::~VoxTexture() {
    if (sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device.device(), sampler, nullptr);
    }
    if (imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(device.device(), imageView, nullptr);
    }
    if (image != VK_NULL_HANDLE) {
        vkDestroyImage(device.device(), image, nullptr);
    }
    if (imageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device.device(), imageMemory, nullptr);
    }
}

std::unique_ptr<VoxTexture> VoxTexture::loadFromFile(VoxDevice& device, const std::string& filename) {
    // We're forcing the texture to have 4 channels (RGBA) regardless of the original image's channels
    // via STBI_rgb_alpha
    const int fixedNumChannels = 4;
    int width, height, channels;
    unsigned char* pixels = stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cout << "Failed to load texture file " << filename << std::endl;
        return nullptr;
    }

    auto texture = std::make_unique<VoxTexture>(device, pixels, width, height, fixedNumChannels);
    stbi_image_free(pixels);
    return texture;
}

std::unique_ptr<VoxTexture> VoxTexture::create2DTextureArrayFromTextureAtlas(VoxDevice& device, const std::string& textureAtlasFilename, int tileSize) {
    // We're forcing the texture to have 4 channels (RGBA) regardless of the original image's channels
    // via STBI_rgb_alpha
    const int fixedNumChannels = 4;
    int width, height, channels;
    unsigned char* pixels = stbi_load(textureAtlasFilename.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cout << "Failed to load texture atlas file " << textureAtlasFilename << std::endl;
        return nullptr;
    }

    // Rearrange the texture atlas into a 2D texture array
    std::vector<unsigned char> textureArrayData(width * height * fixedNumChannels);
    for (int y = 0; y < height; y += tileSize) {
        for (int x = 0; x < width; x += tileSize) {
            for (int ty = 0; ty < tileSize; ++ty) {
                for (int tx = 0; tx < tileSize; ++tx) {
                    int srcIndex = ((y + ty) * width + (x + tx)) * fixedNumChannels;
                    int dstIndex = ((y / tileSize) * (width / tileSize) + (x / tileSize)) * tileSize * tileSize * fixedNumChannels + (ty * tileSize + tx) * fixedNumChannels;
                    memcpy(&textureArrayData[dstIndex], &pixels[srcIndex], fixedNumChannels);
                }
            }
        }
    }

    int arrayLayers = (width / tileSize) * (height / tileSize);
    auto texture = std::make_unique<VoxTexture>(device, textureArrayData.data(), tileSize, tileSize, fixedNumChannels, arrayLayers, true);
    stbi_image_free(pixels);
    return texture;
}


VkDescriptorImageInfo VoxTexture::descriptorInfo() {
    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = imageView;
    imageInfo.sampler = sampler;
    return imageInfo;
}

} // namespace vox