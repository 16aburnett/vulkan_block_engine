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

    // Ensure there is something to upload
    // This shouldnt be the case if the mesh is ready
    if (mesh.vertices.empty())
        return;

    if constexpr (debugEnabled) {
        std::cout << "Uploading subchunk mesh '" << chunkIndexX << ", " << subchunkIndexY << ", " << chunkIndexZ << "' (" << mesh.vertices.size() << " vertices, " << mesh.indices.size() << " indices)" << std::endl;
    }

    // Migrate the generated vertices and indices to GPU buffers
    createVertexBuffer(frameInfo, mesh.vertices);
    // FIXME: We always have indices with vertices, so remove this check
    if (!mesh.indices.empty()) {
        createIndexBuffer(frameInfo, mesh.indices);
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
    if (!blockIds) blockIds = std::make_shared<SubchunkData>();
    blockIds->setBlockId(localX, localY, localZ, blockId);
}

BlockId Subchunk::getBlockId(int localX, int localY, int localZ) {
    if (!blockIds) return BlockId::Air;
    return blockIds->getBlockId(localX, localY, localZ);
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