#include "subchunk.hpp"

#include "block_id.hpp"
#include "block_static_data.hpp"
#include "world.hpp"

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
    attributeDescriptions.push_back({3, 0, VK_FORMAT_R32_UINT        , offsetof(SubchunkVertex, textureId)});
    return attributeDescriptions;
}

Subchunk::Subchunk(VoxDevice& device, World& world, int chunkIndexX, int subchunkIndexY, int chunkIndexZ, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue)
    : device(device), world(world), chunkIndexX(chunkIndexX), subchunkIndexY(subchunkIndexY), chunkIndexZ(chunkIndexZ), texture(textureAtlas), bufferDeletionQueue(bufferDeletionQueue), blockIds(std::make_unique<BlockId[]>(SUBCHUNK_SIZE * SUBCHUNK_SIZE * SUBCHUNK_SIZE)) {
    initializeBlockIds();
}

Subchunk::~Subchunk() = default;

void Subchunk::initializeBlockIds() {
    for (int i = 0; i < SUBCHUNK_SIZE * SUBCHUNK_SIZE * SUBCHUNK_SIZE; ++i) {
        blockIds[i] = BlockId::Air; // Initialize all blocks to Air
    }
}

void Subchunk::generateMesh() {
    if (state != SubchunkState::NoMesh) return;

    vertices.clear();
    indices.clear();

    const int tileSizePixels = 16;
    const int atlasWidthPixels = 160;
    const int atlasHeightPixels = 320;
    const int atlasWidthIndices = atlasWidthPixels / tileSizePixels;
    const int atlasHeightIndices = atlasHeightPixels / tileSizePixels;
    auto addFace = [&](glm::vec3 position0, glm::vec3 position1, glm::vec3 position2, glm::vec3 position3, glm::vec3 normal, uint32_t textureId) {
        const size_t startIndex = vertices.size();
        vertices.push_back(SubchunkVertex{position0, normal, {0.0f, 1.0f}, textureId});
        vertices.push_back(SubchunkVertex{position1, normal, {1.0f, 1.0f}, textureId});
        vertices.push_back(SubchunkVertex{position2, normal, {1.0f, 0.0f}, textureId});
        vertices.push_back(SubchunkVertex{position3, normal, {0.0f, 0.0f}, textureId});

        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 3);
        indices.push_back(startIndex + 0);
    };

    // The world position of the subchunk's origin (minimum corner) in world coordinates
    const int subchunkWorldPositionX = chunkIndexX * SUBCHUNK_SIZE;
    const int subchunkWorldPositionY = subchunkIndexY * SUBCHUNK_SIZE;
    const int subchunkWorldPositionZ = chunkIndexZ * SUBCHUNK_SIZE;

    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int j = 0; j < SUBCHUNK_SIZE; ++j) {
            for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
                // Ensure there is a block to render
                if (getBlockId(i, j, k) == BlockId::Air) continue;
                // +Z face (Front, facing +Z toward viewer)
                const BlockId frontNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i, subchunkWorldPositionY + j, subchunkWorldPositionZ + k + 1);
                const bool isFrontFaceVisible = frontNeighborBlockId == BlockId::Air;
                if (isFrontFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {0.0f, 0.0f, 1.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.front
                    );
                }
                // -Z face (Back, facing -Z away from viewer)
                const BlockId backNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i, subchunkWorldPositionY + j, subchunkWorldPositionZ + k - 1);
                const bool isBackFaceVisible = backNeighborBlockId == BlockId::Air;
                if (isBackFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {0.0f, 0.0f, -1.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.back
                    );
                }
                // +X face (Right)
                const BlockId rightNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i + 1, subchunkWorldPositionY + j, subchunkWorldPositionZ + k);
                const bool isRightFaceVisible = rightNeighborBlockId == BlockId::Air;
                if (isRightFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {1.0f, 0.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.right
                    );
                }
                // -X face (Left)
                const BlockId leftNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i - 1, subchunkWorldPositionY + j, subchunkWorldPositionZ + k);
                const bool isLeftFaceVisible = leftNeighborBlockId == BlockId::Air;
                if (isLeftFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {-1.0f, 0.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.left
                    );
                }
                // +Y face (Top)
                const BlockId topNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i, subchunkWorldPositionY + j + 1, subchunkWorldPositionZ + k);
                const bool isTopFaceVisible = topNeighborBlockId == BlockId::Air;
                if (isTopFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {0.0f, 1.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.top
                    );
                }
                // -Y face (Bottom)
                const BlockId bottomNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i, subchunkWorldPositionY + j - 1, subchunkWorldPositionZ + k);
                const bool isBottomFaceVisible = bottomNeighborBlockId == BlockId::Air;
                // Ignore if bottom of the world
                const bool isAtBottomOfWorld = (subchunkWorldPositionY + j == 0);
                if (isBottomFaceVisible && !isAtBottomOfWorld) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {0.0f, -1.0f, 0.0f},
                        blockStaticData[getBlockId(i, j, k)].textureIds.bottom
                    );
                }
            }
        }
    }

    state = SubchunkState::MeshReadyNotUploaded;
}

void Subchunk::uploadMesh(FrameInfo &frameInfo) {
    if (state != SubchunkState::MeshReadyNotUploaded)
        return;

    // Ensure there is something to upload
    // This shouldnt be the case if the mesh is ready
    if (vertices.empty())
        return;

    std::cout << "Uploading subchunk mesh '" << chunkIndexX << ", " << subchunkIndexY << ", " << chunkIndexZ << "' (" << vertices.size() << " vertices, " << indices.size() << " indices)" << std::endl;

    // Migrate the generated vertices and indices to GPU buffers
    createVertexBuffer(frameInfo, vertices);
    // FIXME: We always have indices with vertices, so remove this check
    if (!indices.empty()) {
        createIndexBuffer(frameInfo, indices);
    }

    // Only decrement once per subchunk upload
    if (frameInfo.bufferUploadsLeftForFrame > 0) {
        frameInfo.bufferUploadsLeftForFrame--;
    }

    // Even though the upload is async, we consider the subchunk ready immediately after issuing the upload commands.
    state = SubchunkState::Ready;
}

void Subchunk::disposeMesh(uint32_t currentFrame) {
    // Add to the deletion queue so these will be properly disposed of when it is safe to do so.
    bufferDeletionQueue.push(currentFrame, std::move(vertexBuffer));
    bufferDeletionQueue.push(currentFrame, std::move(indexBuffer));
    // Both buffers are now owned by the deletion queue, so these should now be nullptrs
    // vertexBuffer.reset();
    // indexBuffer.reset();
    vertexCount = 0;
    indexCount = 0;
    hasIndexBuffer = false;
}

void Subchunk::update() {
    
}

void Subchunk::bind(VkCommandBuffer commandBuffer) {
    // Ensure there is a vertex buffer to bind
    if (!vertexBuffer) {
        std::cout << "No vertex buffer to bind for subchunk at position (" << chunkIndexX << ", " << subchunkIndexY << ", " << chunkIndexZ << ")" << std::endl;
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
        std::cout << "No vertex buffer to draw for subchunk at position (" << chunkIndexX << ", " << subchunkIndexY << ", " << chunkIndexZ << ")" << std::endl;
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

void Subchunk::createVertexBuffer(FrameInfo &frameInfo, const std::vector<SubchunkVertex>& vertices) {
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
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)vertices.data());

    // Create the GPU-only index buffer (delete old one if it exists)
    // if (vertexBuffer)
    //     bufferDeletionQueue.push(std::move(vertexBuffer));
    vertexBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), vertexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void Subchunk::createIndexBuffer(FrameInfo &frameInfo, const std::vector<uint32_t>& indices) {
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
    std::unique_ptr<VoxBuffer> stagingBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    stagingBuffer->map();
    stagingBuffer->writeToBuffer((void*)indices.data());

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
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), indexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

} // namespace vox