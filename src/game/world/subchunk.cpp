#include "subchunk.hpp"

#include "block_id.hpp"
#include "world.hpp"

#include <iostream>

namespace vox {

Subchunk::Subchunk(VoxDevice& device, World& world, int chunkIndexX, int subchunkIndexY, int chunkIndexZ, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue)
    : device(device), world(world), chunkIndexX(chunkIndexX), subchunkIndexY(subchunkIndexY), chunkIndexZ(chunkIndexZ), texture(textureAtlas), bufferDeletionQueue(bufferDeletionQueue) {
    // Initialize the world-space AABB for this subchunk
    aabbMin = glm::vec3(chunkIndexX * CHUNK_SIZE, subchunkIndexY * CHUNK_SIZE, chunkIndexZ * CHUNK_SIZE);
    aabbMax = aabbMin + glm::vec3(CHUNK_SIZE);
}

Subchunk::~Subchunk() = default;

void Subchunk::uploadMesh(FrameInfo &frameInfo) {
    if (state != SubchunkState::MeshReadyNotUploaded)
        return;

    // Ensure there is something to upload (either solid or water mesh)
    // This shouldnt be the case if the mesh is to be uploaded
    if (meshData.solidMesh.vertices.empty() && meshData.waterMesh.vertices.empty())
        return;

    if constexpr (debugEnabled) {
        std::cout << "Uploading subchunk mesh '" << chunkIndexX << ", " << subchunkIndexY << ", " << chunkIndexZ << "' (" << meshData.solidMesh.vertices.size() << " vertices, " << meshData.solidMesh.indices.size() << " indices)" << std::endl;
    }

    // Migrate the generated vertices and indices to GPU buffers
    if (!meshData.solidMesh.vertices.empty()) {
        createVertexBufferForSolidBlocks(frameInfo, meshData.solidMesh.vertices);
        createIndexBufferForSolidBlocks(frameInfo, meshData.solidMesh.indices);
    }
    if (!meshData.waterMesh.vertices.empty()) {
        createVertexBufferForWater(frameInfo, meshData.waterMesh.vertices);
        createIndexBufferForWater(frameInfo, meshData.waterMesh.indices);
    }

    // Only decrement once per subchunk upload
    if (frameInfo.bufferUploadsLeftForFrame > 0) {
        frameInfo.bufferUploadsLeftForFrame--;
    }

    // Even though the upload is async, we consider the subchunk ready immediately after issuing the upload commands.
    state = SubchunkState::Ready;

    // Add to draw list so the world knows to start drawing this subchunk in this frame
    world.addToDrawList(this);
}

void Subchunk::disposeMesh(uint32_t currentFrame) {
    // Add to the deletion queue so these will be properly disposed of when it is safe to do so.
    if (deviceBuffers.solidBlock.vertexBuffer)
        bufferDeletionQueue.push(currentFrame, std::move(deviceBuffers.solidBlock.vertexBuffer));
    if (deviceBuffers.solidBlock.indexBuffer)
        bufferDeletionQueue.push(currentFrame, std::move(deviceBuffers.solidBlock.indexBuffer));
    if (deviceBuffers.water.vertexBuffer)
        bufferDeletionQueue.push(currentFrame, std::move(deviceBuffers.water.vertexBuffer));
    if (deviceBuffers.water.indexBuffer)
        bufferDeletionQueue.push(currentFrame, std::move(deviceBuffers.water.indexBuffer));
    // Both buffers are now owned by the deletion queue, so these should now be nullptrs
    deviceBuffers.solidBlock.vertexCount = 0;
    deviceBuffers.solidBlock.indexCount = 0;
    deviceBuffers.water.vertexCount = 0;
    deviceBuffers.water.indexCount = 0;
}

void Subchunk::update() {
    
}

void Subchunk::setBlockId(int localX, int localY, int localZ, BlockId blockId) {
    if (!blockIds) blockIds = std::make_shared<SubchunkData>();
    blockIds->setBlockId(localX, localY, localZ, blockId);
}

BlockId Subchunk::getBlockId(int localX, int localY, int localZ) {
    if (!blockIds) return BlockId::Air;
    return blockIds->getBlockId(localX, localY, localZ);
}

void Subchunk::createVertexBufferForSolidBlocks(FrameInfo &frameInfo, const std::vector<SubchunkVertex>& vertices) {
    // Ensure there are vertices to create a buffer for
    if (vertices.empty()) {
        deviceBuffers.solidBlock.vertexCount = 0;
        return;
    }
    deviceBuffers.solidBlock.vertexCount = static_cast<uint32_t>(vertices.size());
    assert(deviceBuffers.solidBlock.vertexCount >= 3 && "Vertex count must be at least 3");
    VkDeviceSize bufferSize = sizeof(vertices[0]) * deviceBuffers.solidBlock.vertexCount;
    uint32_t vertexSize = sizeof(vertices[0]);
    uint32_t vertexCount = deviceBuffers.solidBlock.vertexCount;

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
    deviceBuffers.solidBlock.vertexBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), deviceBuffers.solidBlock.vertexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void Subchunk::createIndexBufferForSolidBlocks(FrameInfo &frameInfo, const std::vector<uint32_t>& indices) {
    // Ensure there are indices to create an index buffer
    if (indices.empty()) {
        return;
    }

    // Create index buffer on device
    VkDeviceSize bufferSize = sizeof(indices[0]) * static_cast<uint32_t>(indices.size());
    uint32_t indexSize = sizeof(indices[0]);
    deviceBuffers.solidBlock.indexCount = static_cast<uint32_t>(indices.size());
    uint32_t indexCount = deviceBuffers.solidBlock.indexCount;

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
    deviceBuffers.solidBlock.indexBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        // Using DEVICE-ONLY memory
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), deviceBuffers.solidBlock.indexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void Subchunk::createVertexBufferForWater(FrameInfo &frameInfo, const std::vector<SubchunkWaterVertex>& vertices) {
    // Ensure there are vertices to create a buffer for
    if (vertices.empty()) {
        deviceBuffers.water.vertexCount = 0;
        return;
    }
    deviceBuffers.water.vertexCount = static_cast<uint32_t>(vertices.size());
    assert(deviceBuffers.water.vertexCount >= 3 && "Vertex count must be at least 3");
    VkDeviceSize bufferSize = sizeof(vertices[0]) * deviceBuffers.water.vertexCount;
    uint32_t vertexSize = sizeof(vertices[0]);
    uint32_t vertexCount = deviceBuffers.water.vertexCount;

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

    // Create the GPU-only vertex buffer (delete old one if it exists)
    // if (vertexBuffer)
    //     bufferDeletionQueue.push(std::move(vertexBuffer));
    deviceBuffers.water.vertexBuffer = std::make_unique<VoxBuffer>(
        device,
        vertexSize,
        vertexCount,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), deviceBuffers.water.vertexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

void Subchunk::createIndexBufferForWater(FrameInfo &frameInfo, const std::vector<uint32_t>& indices) {
    // Ensure there are indices to create an index buffer
    if (indices.empty()) {
        return;
    }

    // Create index buffer on device
    VkDeviceSize bufferSize = sizeof(indices[0]) * static_cast<uint32_t>(indices.size());
    uint32_t indexSize = sizeof(indices[0]);
    deviceBuffers.water.indexCount = static_cast<uint32_t>(indices.size());
    uint32_t indexCount = deviceBuffers.water.indexCount;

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
    deviceBuffers.water.indexBuffer = std::make_unique<VoxBuffer>(
        device,
        indexSize,
        indexCount,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        // Using DEVICE-ONLY memory
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    // copy the data from the staging buffer (host) to the GPU buffer (device) across PCIe.
    device.recordCopyBuffer(frameInfo.commandBuffer, stagingBuffer->getBuffer(), deviceBuffers.water.indexBuffer->getBuffer(), bufferSize);

    // Schedule the staging buffer for deletion after the GPU has finished using it
    // We need this as the copy command is async
    bufferDeletionQueue.push(frameInfo.frameIndex, std::move(stagingBuffer));
}

} // namespace vox