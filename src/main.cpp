// Using mimalloc for faster memory allocation/deallocation with multiple threads
// Must be included before any other headers to override new/delete operators
#include <mimalloc-new-delete.h>

// App source includes
#include "game/voxel_game.hpp"

// Std library includes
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
