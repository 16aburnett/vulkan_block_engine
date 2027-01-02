// Using mimalloc for faster memory allocation/deallocation with multiple threads
// Must be included before any other headers to override new/delete operators
#include <mimalloc-new-delete.h>

#ifdef _WIN32
#include <windows.h>
// Exclude rarely-used Windows headers to speed up compilation
#define WIN32_LEAN_AND_MEAN
// Undefine macros that may conflict with other code
#undef near
#undef far
#endif

// App source includes
#include "game/voxel_game.hpp"

// Std library includes
#include <cstdlib>
#include <iostream>

int main() {
    #ifdef _WIN32
    // Increase the main thread priority
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    #endif

    vox::VoxelGame app{};

    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
