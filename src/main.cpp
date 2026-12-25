
#include "game/voxel_game.hpp"

#include <cstdlib>
#include <iostream>

int main() {
    vox::VoxelGame app{};

    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
