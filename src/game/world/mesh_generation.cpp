#include "mesh_generation.hpp"

#include "block_static_data.hpp"
#include "subchunk_vertex.hpp"

#include <cstdint>
#include <vector>

namespace vox {

SubchunkMesh generateMesh(const SubchunkMeshGenerationData& meshData) {
    SubchunkMesh mesh;

    // Ensure there is a valid center subchunk to generate the mesh from
    if (!meshData.center) {
        return mesh;
    }

    // Helper function to add a face to the mesh with the given positions, normal, and texture ID
    auto addFace = [&](glm::vec3 position0, glm::vec3 position1, glm::vec3 position2, glm::vec3 position3, glm::vec3 normal, uint32_t textureId) {
        const size_t startIndex = mesh.vertices.size();
        mesh.vertices.push_back(SubchunkVertex{position0, normal, {0.0f, 1.0f}, textureId});
        mesh.vertices.push_back(SubchunkVertex{position1, normal, {1.0f, 1.0f}, textureId});
        mesh.vertices.push_back(SubchunkVertex{position2, normal, {1.0f, 0.0f}, textureId});
        mesh.vertices.push_back(SubchunkVertex{position3, normal, {0.0f, 0.0f}, textureId});

        mesh.indices.push_back(startIndex + 0);
        mesh.indices.push_back(startIndex + 1);
        mesh.indices.push_back(startIndex + 2);
        mesh.indices.push_back(startIndex + 2);
        mesh.indices.push_back(startIndex + 3);
        mesh.indices.push_back(startIndex + 0);
    };

    // The world position of the subchunk's origin (minimum corner) in world coordinates
    const int subchunkWorldPositionX = meshData.x;
    const int subchunkWorldPositionY = meshData.y;
    const int subchunkWorldPositionZ = meshData.z;

    for (int i = 0; i < SUBCHUNK_SIZE; ++i) {
        for (int j = 0; j < SUBCHUNK_SIZE; ++j) {
            for (int k = 0; k < SUBCHUNK_SIZE; ++k) {
                BlockId blockId = meshData.center->getBlockId(i, j, k);
                // Ensure there is a block to render
                if (blockId == BlockId::Air) continue;
                // +Z face (Front, facing +Z toward viewer)
                // const BlockId frontNeighborBlockId = world.getBlockId(subchunkWorldPositionX + i, subchunkWorldPositionY + j, subchunkWorldPositionZ + k + 1);
                BlockId frontNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (k + 1 < SUBCHUNK_SIZE) {
                    frontNeighborBlockId = meshData.center->getBlockId(i, j, k + 1);
                }
                // Neighbor is in neighboring subchunk
                else if (k + 1 >= SUBCHUNK_SIZE && meshData.front) {
                    frontNeighborBlockId = meshData.front->getBlockId(i, j, 0);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    frontNeighborBlockId = BlockId::Air;
                const bool isFrontFaceVisible = frontNeighborBlockId == BlockId::Air;
                if (isFrontFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {0.0f, 0.0f, 1.0f},
                        blockStaticData[static_cast<int>(blockId)].textureIds.front
                    );
                }
                // -Z face (Back, facing -Z away from viewer)
                BlockId backNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (k - 1 >= 0) {
                    backNeighborBlockId = meshData.center->getBlockId(i, j, k - 1);
                }
                // Neighbor is in neighboring subchunk
                else if (k - 1 < 0 && meshData.back) {
                    backNeighborBlockId = meshData.back->getBlockId(i, j, SUBCHUNK_SIZE - 1);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    backNeighborBlockId = BlockId::Air;
                const bool isBackFaceVisible = backNeighborBlockId == BlockId::Air;
                if (isBackFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {0.0f, 0.0f, -1.0f},
                        blockStaticData[static_cast<int>(blockId)].textureIds.back
                    );
                }
                // +X face (Right)
                BlockId rightNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (i + 1 < SUBCHUNK_SIZE) {
                    rightNeighborBlockId = meshData.center->getBlockId(i + 1, j, k);
                }
                // Neighbor is in neighboring subchunk
                else if (i + 1 >= SUBCHUNK_SIZE && meshData.right) {
                    rightNeighborBlockId = meshData.right->getBlockId(0, j, k);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    rightNeighborBlockId = BlockId::Air;
                const bool isRightFaceVisible = rightNeighborBlockId == BlockId::Air;
                if (isRightFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {1.0f, 0.0f, 0.0f},
                        blockStaticData[static_cast<int>(blockId)].textureIds.right
                    );
                }
                // -X face (Left)
                BlockId leftNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (i - 1 >= 0) {
                    leftNeighborBlockId = meshData.center->getBlockId(i - 1, j, k);
                }
                // Neighbor is in neighboring subchunk
                else if (i - 1 < 0 && meshData.left) {
                    leftNeighborBlockId = meshData.left->getBlockId(SUBCHUNK_SIZE - 1, j, k);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    leftNeighborBlockId = BlockId::Air;
                const bool isLeftFaceVisible = leftNeighborBlockId == BlockId::Air;
                if (isLeftFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 0.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {-1.0f, 0.0f, 0.0f},
                        blockStaticData[static_cast<int>(blockId)].textureIds.left
                    );
                }
                // +Y face (Top)
                BlockId topNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (j + 1 < SUBCHUNK_SIZE) {
                    topNeighborBlockId = meshData.center->getBlockId(i, j + 1, k);
                }
                // Neighbor is in neighboring subchunk
                else if (j + 1 >= SUBCHUNK_SIZE && meshData.up) {
                    topNeighborBlockId = meshData.up->getBlockId(i, 0, k);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    topNeighborBlockId = BlockId::Air;
                const bool isTopFaceVisible = topNeighborBlockId == BlockId::Air;
                if (isTopFaceVisible) {
                    addFace(
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 1.0f},
                        {subchunkWorldPositionX + i + 1.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {subchunkWorldPositionX + i + 0.0f, subchunkWorldPositionY + j + 1.0f, subchunkWorldPositionZ + k + 0.0f},
                        {0.0f, 1.0f, 0.0f},
                        blockStaticData[static_cast<int>(blockId)].textureIds.top
                    );
                }
                // -Y face (Bottom)
                BlockId bottomNeighborBlockId = BlockId::Air;
                // Neighbor is within subchunk
                if (j - 1 >= 0) {
                    bottomNeighborBlockId = meshData.center->getBlockId(i, j - 1, k);
                }
                // Neighbor is in neighboring subchunk
                else if (j - 1 < 0 && meshData.down) {
                    bottomNeighborBlockId = meshData.down->getBlockId(i, SUBCHUNK_SIZE - 1, k);
                }
                // Neighbor is outside the world or neighboring subchunk is empty (assumed all air)
                else 
                    bottomNeighborBlockId = BlockId::Air;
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
                        blockStaticData[static_cast<int>(blockId)].textureIds.bottom
                    );
                }
            }
        }
    }
    return mesh;
}

} // namespace vox