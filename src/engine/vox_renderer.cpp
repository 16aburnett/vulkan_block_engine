#include "vox_renderer.hpp"

#include <array>
#include <stdexcept>

namespace vox {

VoxRenderer::VoxRenderer(VoxWindow& window, VoxDevice& device, FrameProfiler& profiler) : window{window}, device{device}, profiler{profiler} {
    recreateSwapChain();
    createCommandBuffers();

    // Set up query pool (for querying GPU timestamps)
    timestampPeriod = device.getTimestampPeriod();
    VkQueryPoolCreateInfo queryPoolInfo{};
    queryPoolInfo.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    queryPoolInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
    queryPoolInfo.queryCount = 2 * VoxSwapChain::MAX_FRAMES_IN_FLIGHT;

    if (vkCreateQueryPool(device.device(), &queryPoolInfo, nullptr, &queryPool) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create query pool!");
    }
}

VoxRenderer::~VoxRenderer() {
    freeCommandBuffers();

    // Destroy query pool if it was created
    if (queryPool != VK_NULL_HANDLE) {
        vkDestroyQueryPool(device.device(), queryPool, nullptr);
    }
}

void VoxRenderer::recreateSwapChain() {
    auto extent = window.getExtent();
    while (extent.width == 0 || extent.height == 0) {
        extent = window.getExtent();
        glfwWaitEvents();
    }
    vkDeviceWaitIdle(device.device());

    if (swapChain == nullptr) {
        swapChain = std::make_unique<VoxSwapChain>(device, extent, nullptr, profiler);
    } else {
        std::shared_ptr<VoxSwapChain> oldSwapChain = std::move(swapChain);
        swapChain = std::make_unique<VoxSwapChain>(device, extent, oldSwapChain, profiler);

        if (!oldSwapChain->compareSwapFormats(*swapChain.get())) {
            // FIXME: Handle swap chain recreation properly if formats have changed
            throw std::runtime_error("Swap chain image or depth format has changed!");
        }
    }

    // If render pass compatible do nothing else
    // FIXME
}

// Command Buffers:
// In Vulkan, we are not allowed to issue commands directly with function calls.
// Instead, we record commands into command buffers and submit them to the GPU for execution.
void VoxRenderer::createCommandBuffers() {
    commandBuffers.resize(VoxSwapChain::MAX_FRAMES_IN_FLIGHT);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = device.getCommandPool();
    allocInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());

    if (vkAllocateCommandBuffers(device.device(), &allocInfo, commandBuffers.data()) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate command buffers!");
    }

}

void VoxRenderer::freeCommandBuffers() {
    vkFreeCommandBuffers(
        device.device(),
        device.getCommandPool(),
        static_cast<uint32_t>(commandBuffers.size()),
        commandBuffers.data()
    );
    commandBuffers.clear();
}

VkCommandBuffer VoxRenderer::beginFrame () {
    assert(!isFrameStarted && "Frame already started! Can't call VoxRenderer::beginFrame");
    auto result = swapChain->acquireNextImage(&currentImageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapChain();
        return nullptr;
    }

    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        // FIXME: Need to handle swap chain recreation if necessary (e.g., window resize)
        throw std::runtime_error("Failed to acquire swap chain image!");
    }
    isFrameStarted = true;
    auto commandBuffer = getCurrentCommandBuffer();

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        throw std::runtime_error("Failed to begin recording command buffer!");
    }

    // Read GPU time from the last instance of this frame index
    uint32_t queryBase = currentFrameIndex * 2;
    if (hasSubmittedFrame[currentFrameIndex]) {
        uint64_t timestamps[2]{};
        VkResult result = vkGetQueryPoolResults(device.device(), queryPool, queryBase, 2, sizeof(timestamps), timestamps, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
        if (result == VK_SUCCESS) {
            double gpuTimeMs = static_cast<double>(timestamps[1] - timestamps[0]) * timestampPeriod / 1e6;
            profiler.record(ProfileStage::GPUFrame, gpuTimeMs);
        }
    }

    // Reset the query timestamps for this new frame
    vkCmdResetQueryPool(commandBuffer, queryPool, queryBase, 2);
    // Write the start timestamp for this frame
    vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queryPool, queryBase);

    return commandBuffer;
}

void VoxRenderer::endFrame() {
    assert(isFrameStarted && "Frame not started! Can't call VoxRenderer::endFrame");
    auto commandBuffer = getCurrentCommandBuffer();
    
    // Write the end timestamp for this frame
    uint32_t queryBase = currentFrameIndex * 2;
    vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queryPool, queryBase + 1);
    hasSubmittedFrame[currentFrameIndex] = true;
    
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to record command buffer!");
    }
    auto result = swapChain->submitCommandBuffers(&commandBuffer, &currentImageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || window.wasResized()) {
        window.resetResizeFlag();
        recreateSwapChain();
    }
    else if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to submit command buffer!");
    }
    isFrameStarted = false;
    currentFrameIndex = (currentFrameIndex + 1) % VoxSwapChain::MAX_FRAMES_IN_FLIGHT;
}

void VoxRenderer::beginSwapChainRenderPass(VkCommandBuffer commandBuffer) {
    assert(isFrameStarted && "Frame not started! Can't call VoxRenderer::beginSwapChainRenderPass");
    assert(commandBuffer == getCurrentCommandBuffer() && "Command buffer is not the current one!");
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = swapChain->getRenderPass();
    renderPassInfo.framebuffer = swapChain->getFrameBuffer(currentImageIndex);
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = swapChain->getSwapChainExtent();

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = {{0.40f, 0.65f, 0.90f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};
    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(swapChain->getSwapChainExtent().width);
    viewport.height = static_cast<float>(swapChain->getSwapChainExtent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = swapChain->getSwapChainExtent();
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

}

void VoxRenderer::endSwapChainRenderPass(VkCommandBuffer commandBuffer) {
    assert(isFrameStarted && "Frame not started! Can't call VoxRenderer::endSwapChainRenderPass");
    assert(commandBuffer == getCurrentCommandBuffer() && "Command buffer is not the current one!");
    vkCmdEndRenderPass(commandBuffer);
}

} // namespace vox