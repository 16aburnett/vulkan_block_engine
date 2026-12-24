#pragma once

#include "../buffer_deletion_queue.hpp"
#include "block_id.hpp"
#include "../../engine/vox_buffer.hpp"
#include "../../engine/vox_texture.hpp"
#include "../vox_game_object.hpp"
#include "../frame_info.hpp"
#include "mesh_generation.hpp"
#include "subchunk_data.hpp"
#include "subchunk_vertex.hpp"

#include <glm/ext/vector_float3.hpp>

#include <memory>

namespace vox {

// Forward declaration of the World class to avoid circular dependency
class World;

enum class SubchunkState : uint8_t {
    NoMesh,     // Created but block data not finalized yet (tracked via containing Chunk State)
    MeshQueued, // Mesh generation has been queued but not yet completed
    MeshReadyNotUploaded,  // Mesh has been generated, but not yet uploaded to the device
    Ready       // Mesh has been generated and uploaded to the device, ready for rendering
};

/**
 * Represents a subchunk within a chunk.
 * A subchunk is a smaller section of a chunk, typically 16x16x16 blocks.
 * It is used to manage and render parts of a chunk efficiently.
 *
 */
class Subchunk {
public:
    Subchunk(VoxDevice& device, World& world, int chunkIndexX, int subchunkIndexY, int chunkIndexZ, VoxTexture& textureAtlas, BufferDeletionQueue& bufferDeletionQueue);
    ~Subchunk();

    // Delete copy constructor and copy assignment operator to prevent copying
    Subchunk(const Subchunk&) = delete;
    Subchunk& operator=(const Subchunk&) = delete;

    void uploadMesh(FrameInfo &frameInfo);
    void disposeMesh(uint32_t currentFrame);

    void update();
    void bind(VkCommandBuffer commandBuffer);
    void draw(VkCommandBuffer commandBuffer);

    void setBlockId(int localX, int localY, int localZ, BlockId blockId);
    BlockId getBlockId(int localX, int localY, int localZ);
    uint32_t getVertexCount() const { return vertexCount; }
    uint32_t getIndexCount() const { return indexCount; }
    SubchunkState getState() const { return state; }
    void setState(SubchunkState newState) { state = newState; }

    TransformComponent transform{};
    // The texture atlas
    VoxTexture& texture;
    // The index of this subchunk relative to the world
    int chunkIndexX; // The containing chunk's X index
    int subchunkIndexY; // The index of this subchunk along the containing chunk column
    int chunkIndexZ; // The containing chunk's Z index
    // The floored world position of this subchunk (i.e., the position of the subchunk in world coordinates)
    int positionX;
    int positionY;
    int positionZ;
    // The block IDs for this subchunk.
    // Using shared pointer as worker threads may hold a reference to the block IDs concurrently.
    // nullptr indicates that the chunk is empty (all blocks are Air) to save memory.
    std::shared_ptr<SubchunkData> blockIds = nullptr;
    SubchunkMesh mesh;
    size_t drawListIndex = INVALID; // Index of this subchunk in the world's draw list, INVALID if not in the draw list
    // WorldSpace AABB (for frustum culling)
    glm::vec3 aabbMin;
    glm::vec3 aabbMax;
private:
    void createVertexBuffer(FrameInfo &frameInfo, const std::vector<SubchunkVertex>& vertices);
    void createIndexBuffer(FrameInfo &frameInfo, const std::vector<uint32_t>& indices);

    VoxDevice& device;
    // Save a reference to the world this subchunk belongs to
    World& world;
    BufferDeletionQueue& bufferDeletionQueue;

    // Mesh-related resources
    SubchunkState state = SubchunkState::NoMesh;
    // Device buffers
    std::unique_ptr<VoxBuffer> vertexBuffer;
    std::unique_ptr<VoxBuffer> indexBuffer;
    uint32_t vertexCount = 0;
    // FIXME: We really probably dont need hasIndexBuffer, we will always have an index buffer
    bool hasIndexBuffer{false};
    uint32_t indexCount = 0;
};

} // namespace vox