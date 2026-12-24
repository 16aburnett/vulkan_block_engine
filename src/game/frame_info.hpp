#pragma once

#include "../engine/vox_camera.hpp"
#include "debug_state.hpp"
#include "vox_game_object.hpp"
#include "utils/frame_profiler.hpp"

#include <vulkan/vulkan.h>

namespace vox {

#define MAX_POINT_LIGHTS 16

constexpr uint8_t MAX_BUFFER_UPLOADS_PER_FRAME = 4;

struct PointLight {
    alignas(16) glm::vec4 position{}; // w is unused
    alignas(16) glm::vec4 color{}; // w is intensity
};

// Read-only data for the shader pipeline
// Reminder! Alignment is very important!
// - Avoid vec3s, use vec4 and ignore the W component if not needed
// - vec4 and mat4 are naturally aligned to 16 bytes, which is required for uniform buffers
struct GlobalUBO {
    alignas(16) glm::mat4 projection{1.f};
    alignas(16) glm::mat4 view{1.f};
    alignas(16) glm::mat4 inverseView{1.f};
    alignas(16) glm::vec4 ambientLightColor{1.f, 1.f, 1.f, 0.02f}; // w is intensity
    alignas(16) PointLight pointLights[MAX_POINT_LIGHTS];
    alignas(16) int numPointLights{0};
};

struct FrameInfo {
    int frameIndex;
    float frameTime;
    VkCommandBuffer commandBuffer;
    VoxCamera& camera;
    VkDescriptorSet globalDescriptorSet;
    VkDescriptorSet textureDescriptorSet;
    // Storing a map to all the game objects so any system has access to all the game objects
    VoxGameObject::Map &gameObjects;
    // Keeps track of how many buffer uploads are left for this frame
    // We only want to do a few buffer uploads to avoid stalling the frame for too long
    uint8_t bufferUploadsLeftForFrame{MAX_BUFFER_UPLOADS_PER_FRAME};
    FrameProfiler& frameProfiler;
    DebugState& debugState;
};

} // namespace vox