# Vulkan Block Engine

A from-scratch C++/Vulkan voxel/block engine/game, built as a hobby
project to learn more about game engines and GPU programming. This is inspired by Minecraft-style voxel games.

Initially, I am following the tutorial series by Brendan Galea on YouTube ([Playlist](https://www.youtube.com/playlist?list=PL8327DO66nu9qYVKLDmdLW_84-yE4auCR)) to learn Vulkan, so much of the initial Vulkan code credit goes to him.

Goals/Milestones to reach with this project:
- implement much of the same features as my three.js voxel game, and more
- round out the features such that it is a fully playable game, not just a dev space
   - save/load game, start menu, survival mode with enemies, something to progress towards
- push the performance much further than my JavaScript games (stable above 60 fps)
   - background threads for chunk generation (couldn't do this in JavaScript)
- have much larger render distances for a more immersive world
- push the visuals and lighting (dive deep into shaders)
   - stretch goal: ray tracing for beautiful visuals (a big reason for using Vulkan)
- deviate in some way from other standard Voxel/block-based games

## Dependencies

| Dependency                 | How it's obtained                              |
| -------------------------- | ----------------------------------------------- |
| MSYS2 (UCRT64 environment) | Installed separately (see below)                |
| GCC / CMake / Ninja / GDB  | `pacman` (MSYS2)                                |
| Vulkan SDK (`glslc`, headers) | `winget` (Windows-wide install) + `pacman` headers/loader/validation layers |
| GLFW                       | `pacman` (MSYS2, `mingw-w64-ucrt-x86_64-glfw`)  |
| GLM                        | `pacman` (MSYS2, `mingw-w64-ucrt-x86_64-glm`)   |
| tinyobjloader              | Vendored single header in `external/tinyobjloader/` (not packaged in MSYS2) |
| mimalloc                   | `pacman` (MSYS2, `mingw-w64-ucrt-x86_64-mimalloc`) |

**Why MSYS2 instead of WSL2 or Visual Studio:** native Windows build (no
virtualization/GPU-passthrough overhead for Vulkan + RenderDoc/Nsight), bash
shell instead of PowerShell/cmd, while still using the GCC/MinGW toolchain
rather than MSVC.

## Setting up a new machine

1. **Install MSYS2** (https://www.msys2.org/) — default install path
   `C:\msys64` is assumed by `.vscode/cmake-kits.json`; if you install
   elsewhere, update that file's hardcoded paths.

2. **Install the Vulkan SDK** via winget (provides `glslc`, validation layer
   binaries, and SDK headers used by `find_package(Vulkan)`):
   ```powershell
   winget install --id=KhronosGroup.VulkanSDK -e
   ```

3. **Open an MSYS2 UCRT64 terminal** (`C:\msys64\ucrt64.exe`, NOT the default
   `msys2.exe`/MSYS shell — GLFW/GLM/Vulkan dev packages are only published
   in the `ucrt64`/`clang64`/`clangarm64` repos, not the default `mingw64`
   repo) and install the toolchain + libraries:
   ```bash
   pacman -Syu   # update MSYS2 itself first, may ask you to restart the shell
   pacman -S \
     mingw-w64-ucrt-x86_64-toolchain \
     mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja \
     mingw-w64-ucrt-x86_64-gdb \
     mingw-w64-ucrt-x86_64-glfw \
     mingw-w64-ucrt-x86_64-glm \
     mingw-w64-ucrt-x86_64-vulkan-headers \
     mingw-w64-ucrt-x86_64-vulkan-loader \
     mingw-w64-ucrt-x86_64-vulkan-validation-layers \
     mingw-w64-ucrt-x86_64-vk-bootstrap \
     mingw-w64-ucrt-x86_64-vulkan-memory-allocator \
     mingw-w64-ucrt-x86_64-mimalloc
   ```

4. **Add the Vulkan SDK's `glslc` to PATH** by appending to
   `~/.bashrc` (inside MSYS2, this is `C:\msys64\home\<you>\.bashrc`) — adjust
   the SDK version folder to whatever winget installed:
   ```bash
   export VULKAN_SDK="/c/VulkanSDK/<version>"
   export PATH="$VULKAN_SDK/Bin:$PATH"
   ```

5. **Clone this repo**, no other steps needed — `tinyobjloader` is vendored
   directly in `external/`, so there's no separate install step for it.

6. **In VS Code**: install the `clangd` extension and the CMake Tools
   extension, then run "CMake: Select a Kit" -> "MSYS2 UCRT64 GCC". A "MSYS2
   UCRT64" terminal profile is handy for running builds from bash instead of
   PowerShell (Terminal -> Select Default Profile).

## Building and running

From an MSYS2 UCRT64 terminal, in the repo root:
```bash
cmake -G Ninja -B build
cmake --build build
./build/voxel_game.exe
```
Shaders (`shaders/*.vert`/`*.frag`) are automatically compiled to SPIR-V by
CMake via `glslc`; editing a shader and rebuilding recompiles only that
shader.

```bash
cmake -G Ninja -B build && cmake --build build
./build/voxel_game.exe
```
