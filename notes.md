# Notes

Following tutorial from: https://www.youtube.com/watch?v=lr93-_cC8v4&list=PL8327DO66nu9qYVKLDmdLW_84-yE4auCR&index=2


# Game ideas

- automation! (farm, mine, fish, craft, etc)
- better storage on the move (backpacks, what else)
- more industrial/modern than minecraft (cars, planes, boats)
- cities
- 1/8 voxel size vs minecraft (1/2 length for each axis x,y,z)
    - this gives way more freedom in how you can style builds
    - 1 block inclines can be walk-able instead of needing to jump up blocks all the time
    - terrain can look just a tad bit less blocky
    - we should hopefully have the rendering budget for this. maybe not enough to push for smaller though.

# Planned file layout

```
my-3d-game/
├── assets/                 # Raw and compiled game assets
│   ├── models/             # .gltf, .obj, .fbx
│   ├── textures/           # .png, .ktx2, .dds
│   ├── audio/              # .wav, .ogg
│   └── levels/             # World data, chunk presets, configs
├── shaders/                # GPU shader source & compiled binaries
│   ├── src/                # .vert, .frag, .comp, .rgen, .rchit (GLSL/HLSL)
│   └── spv/                # Compiled SPIR-V (.spv) or DXIL binaries (gitignored)
├── src/                    # C++ implementation files (.cpp)
│   ├── core/               # Engine loop, logging, memory allocators, math, job system
│   ├── platform/           # Windowing (GLFW/SDL), OS file I/O, input handling
│   ├── renderer/           # Graphics API abstraction (Vulkan/DX12), pipelines, swapchain
│   ├── world/              # Scene graph, ECS, or voxel chunk/octree management
│   ├── physics/            # Collision detection, raycasting, rigid bodies
│   └── main.cpp            # Entry point
├── include/                # Public headers (.hpp / .h) mirroring src/ (optional)
│   └── engine/             # Keeps #include <engine/renderer/device.hpp> clean
├── external/               # Third-party dependencies (git submodules or FetchContent)
│   ├── glfw/
│   ├── glm/
│   ├── vk-bootstrap/
│   └── vma/                # Vulkan Memory Allocator
├── scripts/                # Build helpers, shader compilation scripts (glslc)
├── tests/                  # Unit tests (Catch2, GoogleTest) for math/chunks
├── build/                  # Out-of-source CMake build artifacts (gitignored)
├── CMakeLists.txt          # Root build configuration
└── .gitignore

```

# Push constants

- A way to send static data to the shader per draw call
- this is typically a very limited amount of memory (128 bytes for some GPUs) so you cannot send a whole lot
    - for sending more data, use UBOs
- But this is a very fast way to send constants to the shader/GPU

# Uniform Buffer Objects (UBOs)

a read-only GPU memory buffer used to pass global, uniform data (such as transformation matrices, camera positions, or lighting parameters) from your CPU code to your shaders.

- Fast, read-only access
- Size limits: minimum maximum size of 16KB per bound UBO (but desktop GPUs allow around 64KB)
    - small, but much larger than push constants
- Strict memory alignment: https://docs.vulkan.org/guide/latest/shader_memory_layout.html
- Cannot be bound directly, must use descriptor sets. This is to force an optimization

# Descriptor sets

Sets of buffer descriptors

```
    Descriptor  ------->  | Uniform buffers |

```

1. Descriptors point to a resource (Example: Image descriptor -> Image)
2. Group descriptors into sets to bind
3. DescriptorSetLayouts need to be provided at pipeline creation
4. Bind descriptor sets before draw call
5. Descriptor sets can only be created using a descriptor pool object

- descriptors cannot be bound individually and must be bound in a set, this is for performance reasons
- descriptors should be grouped into sets based on their binding frequency
- possible layout:
    - set 0: global UBOs - projection + view matrix UBO & point light UBO, other lights, etc
        - bind only once since it does not change depending on object
    - set 1: resources that change per object - textures 
        - bind once per object before each draw

# Billboards

A flat 2D object embedded in the 3D world that is always facing the camera.

- Health bars, player/character nameplates
- Clouds, grass, smoke, particles
- We needed to create a new render system and shaders to implement these

# Specialization Constant

- Tutorial mentioned this is a way to pass constants like MAX_NUM_POINT_LIGHTS to a shader
- this might be worth exploring

# Specular lighting

Diffuse lighting scatters light in all directions. This leads to a matte appearance.

Specular lighting (specifically Blinn-Phong Model) reflects the light more strongly in a direction opposite to the angle of incidence (opposite would be the ray of reflection). This follows a spectrum from matte diffuse materials (matte paint, chalk, plaster) to fully specular materials (mirror, still water).

For the Blinn-Phong model, the shininess is controlled by an arbitrary exponent value. There is also a color component and typically you want this to be a neutral color, but for metals like gold it makes sense to change this.

According to Gemini, Blinn Phong is not a Phyisically Based Rendering model since it can ignore the energy conservation law.

Cook-Torrance BRDF is a modern Physically based rendering model for specular lighting that uses continuous texture maps. This might be something to explore on my own if the tutorial doesnt go into it.

# Texturing

https://www.vkguide.dev/docs/chapter_5

- There is no tutorial in the series on Textures so I need to learn how to do this in Vulkan myself or watch a different tutorial series.
- We already have a memory system with our Buffer class that can migrate memory to the device, so we might be able to copy and tweak this for images. It sounds like images will be slightly different due to other complexities.

- VkImage
    - stores the actual pixel data
    - allocate this on the GPU for optimal performance
    - for the best performance, the image needs a specialized format/layout in memory which can be achieved with VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
- VkImageView
    - A wrapper to a VkImage instance that stores other relevant info for the image.
    - This is fine to allocate on the host - maybe the GPU doesnt use this?
- VkSampler
    - Completely separate path from a texture / VkImage / VkImageView.
    - Samplers hold how exactly the texture is accessed in the shader.
    - You will generally only end up with a few different samplers for an entire engine (not one per texture it seems).
    - The tutorial mentions multiple ways to bind samplers to shaders but it only goes through VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
    - We will need an image view for a particular image and a sampler for how to access that image

- the tutorial uses the stb_image library to load textures

# Rendering the world

- break up the world into chunks
- each chunk is 1 draw call
- on the CPU, we build the geometry for the chunk, ignoring faces that are hidden to save space and time
- instancing does not sound like the correct thing for this
    - in the threejs game I made, I was using an instanced mesh of a quad for the block faces and this gave a huge speedup since it reduced down to a single draw call
    - but this was still super wasteful.
    - 72+ bytes per quad
    - and is not set up to be a good fit for greedy meshing
    - and might not support frustum culling
- merged chunk geometry
    - ~16-32 bytes per quad (or less with bit-packing!)
    - fits with greedy meshing (although i might need more details)
    - per-chunk bounding box for frustum culling

What we should store per vertex
```cpp
struct ChunkVertex {
    glm::vec3 localPos;   // 12 bytes (local chunk position, e.g., 0..16)
    uint32_t  normalId;   // 4 bytes  (0..5 for +X, -X, +Y, -Y, +Z, -Z)
    uint32_t  textureId;  // 4 bytes  (index into your 2D Texture Array)
    float     light;      // 4 bytes  (combined sky/block light + AO factor)
}; // Total: 24 bytes per vertex
```

And then pass the global position of the chunk as a push constant! this keeps localPos from overflowing or dropping in accuracy.

Gemini recommends using a 2D texture array instead of a texture atlas since it works better with greedy meshing and mipmapping far away chunks. Although, I do like working with a texture atlas so it might be fine to start with that first.

- Even with a texture atlas, it stills seems like a nice optimization to only pass a texture ID and to do the id to texture uv on the gpu to save some more space. We kind of do this in threejs where we just hardcode the tile indices and have a function to convert to uv, but we do that on the CPU. and you dont need 2 indicies, just 1 and add the texture atlas size as a constant so you know when to wrap to the next row. It probably doesnt even need to be an uint32 since I doubt there will be millions of block textures, but uint8 (255 elems) might be too small.

- actually, maybe scratch the textureId thing initially, and make that change later.
- for the shader code it is simpler to just pass the uv per texture

Chunk size
- threejs sized chunks at 16xWORLD_HEIGHTx16
- this was great for minimizing draw calls, but according to Gemini, draw calls are less of an overhead for Vulkan especially if we do indirect draw calls which can batch multiple calls into one.
- smaller chunk sizes also allow us to completely ignore entire chunks that are entirely underground or entirely air
- smaller chunk sizes would only require rebuilding the chunk cube when blocks are mined/placed in that specific chunk
- smaller chunk sizes also 
- We can also bump up the size of a chunk to 32x32x32 to cut down on draw calls
- I do not know what size is best for performance. it might be good to experiment

## World
Once we have a chunk able to render, we add another layer on top for managing the world, similar to the threejs clone.

General class for the world manager:

```cpp
class World {
    TerrainGenerator terrainGenerator;
    Map<Chunk> loadedChunks;
};

```

# Lighting

- note: when we get to lighting, retain multiple ways to light the world so we can easily switch between them
    - a light level lighting system
    - a smooth lighting light-level system (interpolates across block face)
    - a normal 3D model lighting system with shadows
    - ray tracing lighting system ;)

# Voxel ray traversal

https://www.youtube.com/watch?v=ztkh1r1ioZo

- i wonder if this could be useful for our project?
- probably not for textured voxels

# Heavy optimizations

- https://www.youtube.com/watch?v=40JzyaOYJeY
    - this one has a ton of tricks to heavly optimize performance
    - greedy meshing
    - packing as little info as possible for the GPU which can significantly increase cache locality
        - 28B/vertex -> 4B/vertex (7x less memory)
        - use voxel local index for the position (6 bits per axis)
        - pass the chunk's origin's global position as a UBO (data per draw)
        - normal can be 0-5 (up, down, left, right, forward, backward) (only 3 bits)
        - 7-8 bits for texture ID
    - if a face is facing away from the current chunk, we can cull it, idk if this is just backface culling
        - gemini calls this Directional Face Culling
        - you could organize faces into their own meshes based on direction
        - this way you can skip drawing entire meshes based on player position
        - this would work especially well with indirect draw calls
    - this video goes into SSBO
        - i have been hearing this a lot, so maybe i really need to learn what this is
        - sounds like it is general memory on the device that you can address based on what draw call index you are on
    - he was able to get 17,000 fps. surely i should be able to at least get 120 fps from some of them
    - it just needs to be fast enough that the bottleneck lies elsewhere.
        - [the monitor's refresh rate being the bottleneck preferably]
    - one thing this does not include is the time it takes to build the mesh on the CPU which is necessary for a fully modifiable world. The threejs block game i made was smooth up until it needed to generate a mesh for new chunks

# Terrain generation

- much of the terrain generation work has already been done in my previous games, I would just need to port it over and expand upon it

## Terrain generation with worker threads

one challenge: now that we are doing terrain gen on a background thread, we cannot simply access adjacent chunks for feature generation that spans chunk boundaries.

There are a couple ways to handle this:
- add a new chunk pipeline pass for features that has access to surrounding chunks
    - this is similar to how the mesh generation needs surrounding subchunks
    - only trigger feature generation when all surrounding (3x3) chunks have their base terrain
    - generate chunk updates for 3x3 chunks and merge in (might yield conflicts?)
- generate features surrounding the current chunk and only update the middle chunk
    - this duplicates work as we generate the trees for the surrounding chunks and discard anything that doesnt fall in the middle chunk
    - but this allows us to still only update a single chunk
    - no additional pipeline stage needed

one thing I am still not completely sure about is features that span more than a 3x3. i dont know if any of the listed methods solve that.

further ideas:
- dont thread feature generation?
    - do we need it to be parallel? trees are only a handful of blocks, surely that doesnt wrack up milliseconds
- lock multiple chunks at a time
    - if doing feature generation, lock the 3x3 chunks so nothing else can touch them, then only move center to ready, and downgrade surrounding?
- just create the feature, then place it? although this does not account for the current state of the chunk, trees IRL mold to their surroundings
