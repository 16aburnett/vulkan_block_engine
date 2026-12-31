#include "voxel_game.hpp"

#include "systems/point_light_system.hpp"
#include "systems/simple_render_system.hpp"
#include "systems/textured_render_system.hpp"
#include "systems/chunk_render_system.hpp"
#include "systems/debug_render_system.hpp"
#include "systems/water_render_system.hpp"
#include "keyboard_movement_controller.hpp"
#include "../engine/vox_buffer.hpp"
#include "../engine/vox_texture.hpp"
#include "utils/frame_profiler.hpp"
#include "utils/timer.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <iostream>
#include <chrono>

// Maximum allowed frame time to prevent large jumps in movement due to low frame rates
#define MAX_FRAME_TIME 0.1f

namespace vox {

VoxelGame::VoxelGame() {
    globalPool = VoxDescriptorPool::Builder{device}
                     .setMaxSets(VoxSwapChain::MAX_FRAMES_IN_FLIGHT + 1)
                     .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VoxSwapChain::MAX_FRAMES_IN_FLIGHT)
                     .addPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VoxSwapChain::MAX_FRAMES_IN_FLIGHT)
                     .build();
    // Load textures first since game objects may depend on them
    loadTextures();
    loadGameObjects();
    bufferDeletionQueue = std::make_unique<BufferDeletionQueue>(device, VoxSwapChain::MAX_FRAMES_IN_FLIGHT);
    world = std::make_unique<World>(device, *textures["block_texture_atlas"], *bufferDeletionQueue, VoxSwapChain::MAX_FRAMES_IN_FLIGHT);
}

VoxelGame::~VoxelGame() {}

void VoxelGame::run() {

    // MAX_FRAMES_IN_FLIGHT dictates how many frames can be processed simultaneously by the swap chain.
    // We're using multiple uniform buffers, one for each frame in flight, to avoid synchronization issues.
    std::vector<std::unique_ptr<VoxBuffer>> uboBuffers(VoxSwapChain::MAX_FRAMES_IN_FLIGHT);
    for (size_t i = 0; i < uboBuffers.size(); i++) {
        uboBuffers[i] = std::make_unique<VoxBuffer>(
            device,
            sizeof(GlobalUBO),
            1,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
                VMA_ALLOCATION_CREATE_MAPPED_BIT,
            device.properties.limits.minUniformBufferOffsetAlignment
        );
        uboBuffers[i]->map();
    }

    // Descriptor set layouts
    // Note: We should probably have a Master Render System that manages all the render systems
    auto globalSetLayout = VoxDescriptorSetLayout::Builder{device}
        .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_ALL_GRAPHICS)
        .build();
    auto textureSetLayout = VoxDescriptorSetLayout::Builder{device}
    .addBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
    .build();

    // Allocate and write descriptor sets
    std::vector<VkDescriptorSet> globalDescriptorSets(VoxSwapChain::MAX_FRAMES_IN_FLIGHT);
    for (int i = 0; i < globalDescriptorSets.size(); ++i) {
        auto bufferInfo = uboBuffers[i]->descriptorInfo();
        VoxDescriptorWriter(*globalSetLayout, *globalPool)
            .writeBuffer(0, &bufferInfo)
            .build(globalDescriptorSets[i]);
    }
    VkDescriptorSet textureDescriptorSets;
    auto texture = textures["block_texture_atlas"].get();
    auto imageInfo = texture->descriptorInfo();
    VoxDescriptorWriter(*textureSetLayout, *globalPool)
        .writeImage(0, &imageInfo)
        .build(textureDescriptorSets);

    // Create render systems
    SimpleRenderSystem simpleRenderSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout()};
    PointLightSystem pointLightSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout()};
    TexturedRenderSystem texturedRenderSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout(), textureSetLayout->getDescriptorSetLayout()};
    ChunkRenderSystem chunkRenderSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout(), textureSetLayout->getDescriptorSetLayout()};
    WaterRenderSystem waterRenderSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout(), textureSetLayout->getDescriptorSetLayout()};
    DebugRenderSystem debugRenderSystem{device, renderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout()};

    // Setup camera and viewer object
    VoxCamera camera{};
    camera.setViewTarget(glm::vec3(0.0f), glm::vec3(16.0f, 0.0f, 16.0f));
    auto viewerObject = VoxGameObject::createGameObject();
    viewerObject.transform.translation = glm::vec3(0.0f, CHUNK_HEIGHT / 2.0f + 20, 0.0f);
    viewerObject.transform.rotation = glm::vec3(glm::radians(-30.0f), glm::radians(180.0f+45.0f), 0.0f);
    KeyboardMovementController cameraController{};

    auto currentTime = std::chrono::high_resolution_clock::now();

    // Main render/update/draw loop
    while (!window.shouldClose()) {
        Timer frameTimer;
        frameTimer.start();

        glfwPollEvents();

        auto newTime = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float, std::chrono::seconds::period>(newTime - currentTime).count();
        currentTime = newTime;
        deltaTime = glm::min(deltaTime, MAX_FRAME_TIME); // Cap frame time to avoid large jumps

        cameraController.moveInPlaneXZ(window.getGLFWwindow(), deltaTime, viewerObject, &camera, debugState);
        camera.setViewYXZ(viewerObject.transform.translation, viewerObject.transform.rotation);

        // Update the camera's projection based on the current aspect ratio.
        // This prevents distortion of the scene when the window's aspect ratio changes (e.g., when resizing the window)
        float aspectRatio = renderer.getAspectRatio();
        camera.setPerspectiveProjection(glm::radians(50.f), aspectRatio, 0.1f, 1000.f);

        Timer acquireTimer;
        acquireTimer.start();
        auto commandBuffer = renderer.beginFrame();
        acquireTimer.stop();
        profiler.record(ProfileStage::Acquire, acquireTimer.getMilliseconds());

        if (commandBuffer) {
            int frameIndex = renderer.getFrameIndex();

            // Clean up buffers that were deleted in the previous instance of this frame index
            Timer bufferDeletionTimer;
            bufferDeletionTimer.start();
            bufferDeletionQueue->flushTimeConstrained(frameIndex, profiler);
            bufferDeletionTimer.stop();
            profiler.record(ProfileStage::BufferDeletion, bufferDeletionTimer.getMilliseconds());

            // Flush arena to ensure any deferred frees are processed
            world->flushBufferArenas(frameIndex);

            FrameInfo frameInfo{
                frameIndex,
                deltaTime,
                commandBuffer,
                camera,
                globalDescriptorSets[frameIndex],
                textureDescriptorSets,
                gameObjects,
                MAX_BUFFER_UPLOADS_PER_FRAME, // Set the number of buffer uploads allowed for this frame
                profiler,
                debugState,
            };

            // update
            GlobalUBO ubo{};
            ubo.projection = camera.getProjection();
            ubo.view = camera.getView();
            ubo.inverseView = camera.getInverseView();
            pointLightSystem.update(frameInfo, ubo);
            uboBuffers[frameIndex]->writeToIndex(&ubo, 0);
            uboBuffers[frameIndex]->flushIndex(0);
            world->update(frameInfo, viewerObject.transform.translation);

            // Tell the GPU to wait for any previous transfers to vertex buffers to complete before rendering
            device.recordTransferToVertexBufferBarrier(frameInfo.commandBuffer);

            // render (record render commands)
            Timer renderRecordTimer;
            renderRecordTimer.start();
            renderer.beginSwapChainRenderPass(commandBuffer);
            simpleRenderSystem.renderGameObjects(frameInfo);
            texturedRenderSystem.renderGameObjects(frameInfo);
            chunkRenderSystem.renderWorld(frameInfo, *world, debugRenderSystem);
            waterRenderSystem.renderWorld(frameInfo, *world, debugRenderSystem);
            debugRenderSystem.render(frameInfo);
            // point light is transparent so render it after the opaque objects
            pointLightSystem.render(frameInfo);
            renderer.endSwapChainRenderPass(commandBuffer);
            renderRecordTimer.stop();
            profiler.record(ProfileStage::Record, renderRecordTimer.getMilliseconds());

            // End frame and submit commands to the GPU
            Timer renderEndFrameTimer;
            renderEndFrameTimer.start();
            renderer.endFrame();
            renderEndFrameTimer.stop();
            profiler.record(ProfileStage::EndFramePresent, renderEndFrameTimer.getMilliseconds());
        }
        frameTimer.stop();
        profiler.recordFrameTime(frameTimer.getMilliseconds());
        profiler.update();
    }

    // Wait for the device to finish all operations before exiting to ensure proper cleanup.
    vkDeviceWaitIdle(device.device());
}

void VoxelGame::loadTextures() {
    std::cout << "Loading textures..." << std::endl;

    std::cout << "   Loading block_texture_atlas.png" << std::endl;
    textures["block_texture_atlas"] = VoxTexture::create2DTextureArrayFromTextureAtlas(device, "textures/block_texture_atlas.png", 16);
    std::cout << "   Texture loaded: block_texture_atlas.png" << std::endl;

    std::cout << "All textures loaded." << std::endl;
}

void VoxelGame::loadGameObjects() {
    // // Smooth vase model
    // std::shared_ptr<VoxModel> smoothVaseModel = VoxModel::createModelFromFile(device, "models/smooth_vase.obj");
    // std::cout << "Model created: smooth_vase.obj" << std::endl;
    // std::cout << "  Vertex count: " << smoothVaseModel->getVertexCount() << std::endl;
    // std::cout << "  Index count: " << smoothVaseModel->getIndexCount() << std::endl;
    // VoxGameObject gameObject = VoxGameObject::createGameObject();
    // gameObject.model = smoothVaseModel;
    // gameObject.color = {1.0f, 1.0f, 1.0f};
    // gameObject.transform.translation = {-0.5f, -0.5f, 0.0f};
    // // Rotate for right handedness
    // gameObject.transform.rotation = glm::vec3{glm::pi<float>(), 0.0f, 0.0f};
    // gameObject.transform.scale = glm::vec3{3.f, 2.f, 3.f};
    // gameObjects.emplace(gameObject.getId(), std::move(gameObject));

    // // Flat vase model
    // std::shared_ptr<VoxModel> flatVaseModel = VoxModel::createModelFromFile(device, "models/flat_vase.obj");
    // std::cout << "Model created: flat_vase.obj" << std::endl;
    // std::cout << "  Vertex count: " << flatVaseModel->getVertexCount() << std::endl;
    // std::cout << "  Index count: " << flatVaseModel->getIndexCount() << std::endl;
    // VoxGameObject gameObject2 = VoxGameObject::createGameObject();
    // gameObject2.model = flatVaseModel;
    // gameObject2.color = {1.0f, 1.0f, 1.0f};
    // gameObject2.transform.translation = {0.5f, -0.5f, 0.0f};
    // gameObject2.transform.rotation = glm::vec3{glm::pi<float>(), 0.0f, 0.0f};
    // gameObject2.transform.scale = glm::vec3{3.f, 2.f, 3.f};
    // gameObjects.emplace(gameObject2.getId(), std::move(gameObject2));

    // // Floor
    // std::shared_ptr<VoxModel> quadModel = VoxModel::createModelFromFile(device, "models/quad.obj");
    // std::cout << "Model created: quad.obj" << std::endl;
    // std::cout << "  Vertex count: " << quadModel->getVertexCount() << std::endl;
    // std::cout << "  Index count: " << quadModel->getIndexCount() << std::endl;
    // VoxGameObject gameObject3 = VoxGameObject::createGameObject();
    // gameObject3.model = quadModel;
    // gameObject3.color = {1.0f, 1.0f, 1.0f};
    // gameObject3.transform.translation = {0.0f, -0.75f, 0.0f};
    // gameObject3.transform.rotation = glm::vec3{glm::pi<float>(), 0.0f, 0.0f};
    // gameObject3.transform.scale = glm::vec3{3.f};
    // gameObjects.emplace(gameObject3.getId(), std::move(gameObject3));

    // // Ceiling
    // std::shared_ptr<VoxModel> quadModel2 = VoxModel::createModelFromFile(device, "models/quad.obj");
    // std::cout << "Model created: quad.obj" << std::endl;
    // std::cout << "  Vertex count: " << quadModel2->getVertexCount() << std::endl;
    // std::cout << "  Index count: " << quadModel2->getIndexCount() << std::endl;
    // VoxGameObject gameObject4 = VoxGameObject::createGameObject();
    // gameObject4.model = quadModel2;
    // gameObject4.color = {1.0f, 1.0f, 1.0f};
    // gameObject4.transform.translation = {0.0f, 2.0f, 0.0f};
    // gameObject4.transform.scale = glm::vec3{3.f};
    // gameObjects.emplace(gameObject4.getId(), std::move(gameObject4));

    // // Point lights
    // std::vector<glm::vec4> pointLightColors = {
    //     // {1.0f, 1.0f, 1.0f, 1.f}, // White
    //     // Primary colors (RGB)
    //     // {1.0f, 0.0f, 0.0f, 1.f}, // Red
    //     // {0.0f, 1.0f, 0.0f, 1.f}, // Green
    //     // {0.0f, 0.0f, 1.0f, 1.f}, // Blue
    //     // Secondary colors (combinations of primary colors)
    //     {0.0f, 1.0f, 1.0f, 1.f}, // Cyan = Green + Blue
    //     {1.0f, 0.0f, 1.0f, 1.f}, // Magenta = Red + Blue
    //     {1.0f, 1.0f, 0.0f, 1.f}, // Yellow = Red + Green
    //     // Tertiary colors (combinations of primary and secondary colors)
    //     // {1.0f, 0.5f, 0.0f, 1.f}, // Orange = Red + Yellow
    //     // {0.5f, 1.0f, 0.0f, 1.f}, // Chartreuse = Green + Yellow
    //     // {0.5f, 1.0f, 0.5f, 1.f}, // Spring Green = Green + Cyan
    //     // {0.0f, 0.5f, 1.0f, 1.f}, // Azure = Blue + Cyan
    //     // {0.5f, 0.0f, 1.0f, 1.f}, // Purple = Blue + Magenta
    //     // {1.0f, 0.0f, 0.5f, 1.f}, // Rose = Red + Magenta
    // };

    // for (int i = 0; i < pointLightColors.size(); ++i) {
    //     VoxGameObject pointLight = VoxGameObject::createPointLight(1.0f);
    //     pointLight.color = pointLightColors[i];
    //     auto rotateLight = glm::rotate(
    //         glm::mat4(1.0f),
    //         (i * glm::two_pi<float>()) / pointLightColors.size(),
    //         {0.0f, 1.0f, 0.0f}
    //     );
    //     pointLight.transform.translation = glm::vec3(rotateLight * glm::vec4(-1.0f, 1.0f, -1.0f, 1.0f));
    //     gameObjects.emplace(pointLight.getId(), std::move(pointLight));
    // }
    // std::cout << "Point lights created: " << pointLightColors.size() << std::endl;

    // std::shared_ptr<VoxModel> texturedCubeModel = VoxModel::createModelFromFile(device, "models/textured_cube.obj");
    // std::cout << "Model created: textured_cube.obj" << std::endl;
    // std::cout << "  Vertex count: " << texturedCubeModel->getVertexCount() << std::endl;
    // std::cout << "  Index count: " << texturedCubeModel->getIndexCount() << std::endl;
    // VoxGameObject texturedCube = VoxGameObject::createGameObject();
    // texturedCube.model = texturedCubeModel;
    // texturedCube.texture = textures["block_texture_atlas"].get();
    // texturedCube.color = {1.0f, 1.0f, 1.0f};
    // texturedCube.transform.translation = {0.0f, -0.5f, 0.0f};
    // // No need to rotate, cube mesh and textures are already right handed
    // texturedCube.transform.scale = glm::vec3{0.1f};
    // gameObjects.emplace(texturedCube.getId(), std::move(texturedCube));
}

} // namespace vox