#pragma once

#include "../engine/vox_descriptor.hpp"
#include "../engine/vox_device.hpp"
#include "debug_state.hpp"
#include "vox_game_object.hpp"
#include "../engine/vox_renderer.hpp"
#include "../engine/vox_window.hpp"
#include "../engine/vox_texture.hpp"
#include "buffer_deletion_queue.hpp"
#include "world/world.hpp"

#include <unordered_map>

namespace vox {

class VoxelGame {
public:
    static constexpr int WIDTH = 800;
    static constexpr int HEIGHT = 600;

    VoxelGame();
    ~VoxelGame();

    VoxelGame(const VoxelGame &) = delete;
    VoxelGame &operator=(const VoxelGame &) = delete;

    void run();

private:
    void loadGameObjects();
    void loadTextures();

    VoxWindow window{WIDTH, HEIGHT, "Vox Window"};
    VoxDevice device{window};
    FrameProfiler profiler;
    VoxRenderer renderer{window, device, profiler};
    // note: order of declarations matter, globalPool should be declared after device
    std::unique_ptr<VoxDescriptorPool> globalPool{};
    VoxGameObject::Map gameObjects;
    std::unordered_map<std::string, std::unique_ptr<VoxTexture>> textures;
    std::unique_ptr<BufferDeletionQueue> bufferDeletionQueue;
    std::unique_ptr<World> world;

    DebugState debugState;
};

} // namespace vox