#pragma once

#include "vox_window.hpp"
#include "vox_device.hpp"
#include "vox_swap_chain.hpp"
#include "../game/utils/frame_profiler.hpp"

#include <memory>
#include <vector>
#include <cassert>

namespace vox {

class VoxRenderer {
public:
    VoxRenderer(VoxWindow& window, VoxDevice& device, FrameProfiler& profiler);
    ~VoxRenderer();

    VoxRenderer(const VoxRenderer &) = delete;
    VoxRenderer &operator=(const VoxRenderer &) = delete;

    int getFrameIndex() const {
        assert(isFrameStarted && "Cannot get frame index when frame is not in progress");
        return currentFrameIndex;
    }

    VkCommandBuffer beginFrame();
    void endFrame();
    void beginSwapChainRenderPass(VkCommandBuffer commandBuffer);
    void endSwapChainRenderPass(VkCommandBuffer commandBuffer);

    VkRenderPass getSwapChainRenderPass() const { return swapChain->getRenderPass(); }
    float getAspectRatio() const { return swapChain->extentAspectRatio(); }
    bool isFrameInProgress() const { return isFrameStarted; }
    VkCommandBuffer getCurrentCommandBuffer() const {
        assert(isFrameStarted && "Cannot get current command buffer when frame is not in progress");
        return commandBuffers[currentFrameIndex];
    }


private:
    void createCommandBuffers();
    void freeCommandBuffers();
    void recreateSwapChain();

    VoxWindow& window;
    VoxDevice& device;
    std::unique_ptr<VoxSwapChain> swapChain;
    std::vector<VkCommandBuffer> commandBuffers;
    uint32_t currentImageIndex;
    int currentFrameIndex{0};
    bool isFrameStarted{false};

    VkQueryPool queryPool{VK_NULL_HANDLE};
    float timestampPeriod{0.0f};
    std::array<bool, VoxSwapChain::MAX_FRAMES_IN_FLIGHT> hasSubmittedFrame{};
    FrameProfiler& profiler;
};

} // namespace vox
