#pragma once

#include "../buffer_deletion_queue.hpp"
#include "block_id.hpp"
#include "../../engine/vox_buffer.hpp"
#include "../../engine/vox_texture.hpp"
#include "../vox_game_object.hpp"
#include "../vox_frame_info.hpp"

#include <glm/ext/vector_float3.hpp>

#include <memory>

namespace vox {

constexpr int SUBCHUNK_SIZE = 16;

// Forward declaration of the World class to avoid circular dependency
class World;

enum class SubchunkState : uint8_t {
    NoMesh,     // Created but block data not finalized yet (tracked via containing Chunk State)
    MeshQueued, // Mesh generation has been queued but not yet completed
    MeshReadyNotUploaded,  // Mesh has been generated, but not yet uploaded to the device
    Ready       // Mesh has been generated and uploaded to the device, ready for rendering
};

struct SubchunkVertex {
    glm::vec3 localPos;   // 12 bytes (local chunk position, e.g., 0..16)
    glm::vec3 normal;     // 12 bytes (local normal vector)
    glm::vec2 texCoord;   // 8 bytes (texture coordinates)
    uint32_t textureId;    // 4 bytes (index into Texture Atlas)

    // Optimization opportunity: store normal and texture coordinates as compact IDs instead of full vectors
    // Then calculate the actual normal vector and texture coordinates in the shader using these IDs
    // uint32_t  normalId;   // 4 bytes  (0..5 for +X, -X, +Y, -Y, +Z, -Z)
    // uint32_t  textureId;  // 4 bytes  (index into Texture Atlas)
    // float     light;      // 4 bytes  (combined sky/block light + AO factor)

    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
}; // Total: 36 bytes per vertex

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

    void initializeBlockIds();
    void generateMesh();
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
private:
    void createVertexBuffer(FrameInfo &frameInfo, const std::vector<SubchunkVertex>& vertices);
    void createIndexBuffer(FrameInfo &frameInfo, const std::vector<uint32_t>& indices);

    VoxDevice& device;
    // Save a reference to the world this subchunk belongs to
    World& world;
    BufferDeletionQueue& bufferDeletionQueue;
    std::unique_ptr<BlockId[]> blockIds;

    // Mesh-related resources
    SubchunkState state = SubchunkState::NoMesh;
    std::vector<SubchunkVertex> vertices;
    std::vector<uint32_t> indices;
    std::unique_ptr<VoxBuffer> vertexBuffer;
    uint32_t vertexCount = 0;
    // FIXME: We really probably dont need hasIndexBuffer, we will always have an index buffer
    bool hasIndexBuffer{false};
    std::unique_ptr<VoxBuffer> indexBuffer;
    uint32_t indexCount = 0;
};

} // namespace vox