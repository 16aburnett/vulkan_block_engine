#include "subchunk.hpp"

#include "block_id.hpp"
#include "block_static_data.hpp"
#include <iostream>

namespace vox {

std::vector<VkVertexInputBindingDescription> SubchunkVertex::getBindingDescriptions() {
    std::vector<VkVertexInputBindingDescription> bindingDescriptions(1);
    bindingDescriptions[0].binding = 0;
    bindingDescriptions[0].stride = sizeof(SubchunkVertex);
    bindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return bindingDescriptions;
}

std::vector<VkVertexInputAttributeDescription> SubchunkVertex::getAttributeDescriptions() {
    std::vector<VkVertexInputAttributeDescription> attributeDescriptions{};
    attributeDescriptions.push_back({0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SubchunkVertex, localPos)});
    attributeDescriptions.push_back({1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SubchunkVertex, normal)});
    attributeDescriptions.push_back({2, 0, VK_FORMAT_R32G32_SFLOAT   , offsetof(SubchunkVertex, texCoord)});
    return attributeDescriptions;
}

Subchunk::Subchunk(VoxDevice& device, int chunkIndexX, int chunkIndexY, int chunkIndexZ, VoxTexture& textureAtlas)
    : device(device), chunkIndexX(chunkIndexX), chunkIndexY(chunkIndexY), chunkIndexZ(chunkIndexZ), texture(textureAtlas), blockIds(std::make_unique<BlockId[]>(SUBCHUNK_SIZE * SUBCHUNK_SIZE * SUBCHUNK_SIZE)) {
    initializeBlockIds();
}

Subchunk::~Subchunk() = default;

void Subchunk::initializeBlockIds() {
    for (int i = 0; i < SUBCHUNK_SIZE * SUBCHUNK_SIZE * SUBCHUNK_SIZE; ++i) {
        blockIds[i] = BlockId::Air; // Initialize all blocks to Air
    }
}

void Subchunk::generateMesh() {
    if (!needsMeshGeneration) return;

    std::vector<SubchunkVertex> vertices;
    std::vector<uint32_t> indices;

    const int tileSizePixels = 16;
    const int atlasWidthPixels = 160;
    const int atlasHeightPixels = 320;
    const int atlasWidthIndices = atlasWidthPixels / tileSizePixels;
    const int atlasHeightIndices = atlasHeightPixels / tileSizePixels;
    auto addFace = [&](glm::vec3 position0, glm::vec3 position1, glm::vec3 position2, glm::vec3 position3, glm::vec3 normal, int textureId) {
        const int texCoordIndexU = textureId % atlasWidthIndices;
        const int texCoordIndexV = textureId / atlasWidthIndices;
        const float texCoordMinX = float(texCoordIndexU * tileSizePixels) / float(atlasWidthPixels);
        const float texCoordMinY = float(texCoordIndexV * tileSizePixels) / float(atlasHeightPixels);
        const float texCoordMaxX = texCoordMinX + float(tileSizePixels) / float(atlasWidthPixels);
        const float texCoordMaxY = texCoordMinY + float(tileSizePixels) / float(atlasHeightPixels);

        const size_t startIndex = vertices.size();
        vertices.push_back(SubchunkVertex{position0, normal, {texCoordMinX, texCoordMaxY}});
        vertices.push_back(SubchunkVertex{position1, normal, {texCoordMaxX, texCoordMaxY}});
        vertices.push_back(SubchunkVertex{position2, normal, {texCoordMaxX, texCoordMinY}});
        vertices.push_back(SubchunkVertex{position3, normal, {texCoordMinX, texCoordMinY}});

        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 3);
        indices.push_back(startIndex + 0);
    };

    const int chunkPositionX = chunkIndexX * SUBCHUNK_SIZE;
    const int chunkPositionY = chunkIndexY * SUBCHUNK_SIZE;
    const int chunkPositionZ = chunkIndexZ * SUBCHUNK_SIZE;

    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int j = 0; j < SUBCHUNK_SIZE; ++j) {
            for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
                // Ensure there is a block to render
                if (getBlockId(i, j, k) == BlockId::Air) continue;
                // +Z face (Front, facing +Z toward viewer)
                const bool hasFrontNeighbor = k + 1 < SUBCHUNK_SIZE;
                const bool isFrontFaceVisible = !hasFrontNeighbor || getBlockId(i, j, k + 1) == BlockId::Air;
                if (isFrontFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {0.0f, 0.0f, 1.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.front
                    );
                }
                // -Z face (Back, facing -Z away from viewer)
                const bool hasBackNeighbor = k - 1 >= 0;
                const bool isBackFaceVisible = !hasBackNeighbor || getBlockId(i, j, k - 1) == BlockId::Air;
                if (isBackFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {0.0f, 0.0f, -1.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.back
                    );
                }
                // +X face (Right)
                const bool hasRightNeighbor = i + 1 < SUBCHUNK_SIZE;
                const bool isRightFaceVisible = !hasRightNeighbor || getBlockId(i + 1, j, k) == BlockId::Air;
                if (isRightFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {1.0f, 0.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.right
                    );
                }
                // -X face (Left)
                const bool hasLeftNeighbor = i - 1 >= 0;
                const bool isLeftFaceVisible = !hasLeftNeighbor || getBlockId(i - 1, j, k) == BlockId::Air;
                if (isLeftFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {-1.0f, 0.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.left
                    );
                }
                // +Y face (Top)
                const bool hasTopNeighbor = j + 1 < SUBCHUNK_SIZE;
                const bool isTopFaceVisible = !hasTopNeighbor || getBlockId(i, j + 1, k) == BlockId::Air;
                if (isTopFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 1.0f, chunkPositionZ + k + 0.0f},
                        {0.0f, 1.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.top
                    );
                }
                // -Y face (Bottom)
                const bool hasBottomNeighbor = j - 1 >= 0;
                const bool isBottomFaceVisible = !hasBottomNeighbor || getBlockId(i, j - 1, k) == BlockId::Air;
                if (isBottomFaceVisible) {
                    addFace(
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 0.0f},
                        {chunkPositionX + i + 1.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {chunkPositionX + i + 0.0f, chunkPositionY + j + 0.0f, chunkPositionZ + k + 1.0f},
                        {0.0f, -1.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.bottom
                    );
                }
            }
        }
    }

    // Migrate the generated vertices and indices to GPU buffers
    createVertexBuffer(vertices);
    if (!indices.empty()) {
        createIndexBuffer(indices);
    }

    needsMeshGeneration = false;
}

void Subchunk::update() {
    
}

void Subchunk::bind(VkCommandBuffer commandBuffer) {
    // Ensure there is a vertex buffer to bind
    if (!vertexBuffer) {
        std::cout << "No vertex buffer to bind for subchunk at position (" << chunkIndexX << ", " << chunkIndexY << ", " << chunkIndexZ << ")" << std::endl;
        return;
    }
    VkBuffer buffers[] = {vertexBuffer->getBuffer()};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);
    if (hasIndexBuffer) {
        vkCmdBindIndexBuffer(commandBuffer, indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);
    }
}

void Subchunk::draw(VkCommandBuffer commandBuffer) {
    if (!vertexBuffer) {
        std::cout << "No vertex buffer to draw for subchunk at position (" << chunkIndexX << ", " << chunkIndexY << ", " << chunkIndexZ << ")" << std::endl;
        return;
    }
    if (hasIndexBuffer) {
        vkCmdDrawIndexed(commandBuffer, indexCount, 1, 0, 0, 0);
    } else {
        vkCmdDraw(commandBuffer, vertexCount, 1, 0, 0);
    }
}

void Subchunk::setBlockId(int localX, int localY, int localZ, BlockId blockId) {
    int index = localX + SUBCHUNK_SIZE * (localY + SUBCHUNK_SIZE * localZ);
    blockIds[index] = blockId;
}

BlockId Subchunk::getBlockId(int localX, int localY, int localZ) {
    int index = localX + SUBCHUNK_SIZE * (localY + SUBCHUNK_SIZE * localZ);
    return blockIds[index];
}

void Subchunk::createVertexBuffer(const std::vector<SubchunkVertex>& vertices) {
    // Ensure there are vertices to create a buffer for
    if (vertices.empty()) {
        vertexCount = 0;
        return;
    }
    vertexCount = static_cast<uint32_t>(vertices.size());
    assert(vertexCount >= 3 && "Vertex count must be at least 3");
    VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;
    uint32_t vertexSize = sizeof(vertices[0]);

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    VoxBuffer stagingBuffer{
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    };
    stagingBuffer.map();
    stagingBuffer.writeToBuffer((void*)vertices.data());

    // Create the GPU-only index buffer
    vertexBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.copyBuffer(stagingBuffer.getBuffer(), vertexBuffer->getBuffer(), bufferSize);
}

void Subchunk::createIndexBuffer(const std::vector<uint32_t>& indices) {
    indexCount = static_cast<uint32_t>(indices.size());
    hasIndexBuffer = indexCount > 0;

    // Ensure there is an index buffer to create
    if (!hasIndexBuffer) {
        return;
    }

    // Create index buffer on device
    VkDeviceSize bufferSize = sizeof(indices[0]) * indexCount;
    uint32_t indexSize = sizeof(indices[0]);

    // GPU cannot read from host heap memory directly (not driver-allocated), so we first
    // copy into a staging buffer: memory the Vulkan driver allocated as HOST_VISIBLE,
    // meaning both the CPU (via map/write) and GPU (via DMA) can access it.
    VoxBuffer stagingBuffer{
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    };
    stagingBuffer.map();
    stagingBuffer.writeToBuffer((void*)indices.data());

    // Create the GPU-only index buffer
    indexBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        // Using DEVICE-ONLY memory
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.copyBuffer(stagingBuffer.getBuffer(), indexBuffer->getBuffer(), bufferSize);
}

} // namespace vox