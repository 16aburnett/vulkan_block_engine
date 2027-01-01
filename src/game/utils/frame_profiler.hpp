#pragma once

#include <array>
#include <chrono>
#include <vector>

namespace vox {

/*
 * How to Read the Profiler Output
 * ---------------------------------------------------------------------------
 * Frame time is NOT (CPU + GPU). CPU and GPU run in parallel, so total Frame
 * time is roughly max(CPU work, GPU work).
 *
 *   - Acquire:          CPU wait on vkWaitForFences / vkAcquireNextImageKHR.
 *                       Low (~0.2-0.5 ms) = GPU is keeping up.
 *                       High = CPU is waiting on a busy GPU or V-Sync.
 *   - Buffer Deletion:  CPU time freeing unloaded chunk buffers.
 *                       Spikes here while flying = too many buffers destroyed in one frame.
 *   - World::update:    Chunk/mesh queue management and staging uploads.
 *                       (Mesh Upload only measures CPU prep/submit, NOT GPU transfer.)
 *   - Record:           CPU time building Vulkan draw commands.
 *                       High regardless of GPU = CPU-bound in renderWorld().
 *   - EndFrame/Present: vkEndCommandBuffer + vkQueueSubmit + vkQueuePresentKHR.
 *                       High = GPU is backed up and swapchain is stalling the CPU
 *                       to wait out the remaining GPU frame time.
 *   - GPUFrame (async): Actual GPU execution time via VkQueryPool timestamps.
 *                       Runs in parallel with CPU stages, so %Frame is omitted.
 *                       EndFrame ~= GPU time previous frame - CPU time this frame
 *
 * Quick Diagnosis:
 *   - GPUFrame ~= Frame (and EndFrame/Present is high)  -> GPU-bound
 *   - GPUFrame << Frame (and Record/Update is high)     -> CPU-bound
 *   - V-Sync locked? Ignore %Frame and trust raw Avg(ms) / Max(ms).
 */

enum ProfileStage {
    Acquire,
    BufferDeletion,
    BufferDeletionPerElem,
    WorldUpdate,
    WorldQueueUnload,
    WorldUnloadApply,
    WorldLoad,
    WorldTerrainQueue,
    WorldTerrainApply,
    WorldMeshQueue,
    WorldMeshApply,
    WorldMeshUpload,
    WorldFrustumCulling,
    Record,
    EndFrame,
    EndFrameWaitFences,
    EndFrameResetFences,
    EndFrameQueueSubmit,
    EndFramePresent,
    GPUFrame,

    // Marks the total number of profiling stages.
    // This should always be the last element in the enum.
    // Add new profiling stages above this line.
    Count
};

constexpr std::string_view to_string(ProfileStage s) noexcept {
    switch (s) {
        case ProfileStage::Acquire:                 return "Acquire";
        case ProfileStage::BufferDeletion:          return "Buffer Deletion";
        case ProfileStage::BufferDeletionPerElem:   return "  per element";
        case ProfileStage::WorldUpdate:             return "World::update";
        case ProfileStage::WorldQueueUnload:        return "  Unload Queue";
        case ProfileStage::WorldUnloadApply:        return "  Unload Apply";
        case ProfileStage::WorldLoad:               return "  Load";
        case ProfileStage::WorldTerrainQueue:       return "  Terrain Queue";
        case ProfileStage::WorldTerrainApply:       return "  Terrain Apply";
        case ProfileStage::WorldMeshQueue:          return "  Mesh Queue";
        case ProfileStage::WorldMeshApply:          return "  Mesh Apply";
        case ProfileStage::WorldMeshUpload:         return "  Mesh Upload";
        case ProfileStage::WorldFrustumCulling:     return "  Frustum Culling";
        case ProfileStage::Record:                  return "Record";
        case ProfileStage::EndFrame:                return "EndFrame";
        case ProfileStage::EndFrameWaitFences:      return "  Wait Fences";
        case ProfileStage::EndFrameResetFences:     return "  Reset Fences";
        case ProfileStage::EndFrameQueueSubmit:     return "  Queue Submit";
        case ProfileStage::EndFramePresent:         return "  Present";
        case ProfileStage::GPUFrame:                return "GPUFrame (async)";
        case ProfileStage::Count:                   return "Count<dont_use>";
    }
    return "Unknown";
}

std::ostream& operator<<(std::ostream& os, ProfileStage s);

struct ProfileStageStats {
    double sumMs;
    double maxMs;
    int count;
    uint32_t sumElements;
    uint32_t maxElements;
    uint32_t minElements;
    uint32_t elemAtMax;
    double sumMsPerElement;
    double maxMsPerElement;
    // Counts non-zero elements recorded for this stage.
    int nonZeroElementSamples;
};

class FrameProfiler {
public:
    FrameProfiler();
    ~FrameProfiler();

    // Delete copy constructor and copy assignment operator to prevent copying.
    FrameProfiler(const FrameProfiler&) = delete;
    FrameProfiler& operator=(const FrameProfiler&) = delete;

    /// Records the time taken for the current frame.
    /// @param timeMs The time taken for the frame in milliseconds.
    void recordFrameTime(double timeMs);

    /// Records the time taken for a specific profiling stage.
    /// @param stage The profiling stage to record.
    /// @param timeMs The time taken for the stage in milliseconds.
    void record(ProfileStage stage, double timeMs, uint32_t elements = 0);

    /// Updates the profiler, typically called once per frame.
    /// This should be called after all stages for the current frame have been recorded.
    void update();

private:
    std::chrono::high_resolution_clock::time_point m_lastPrintTime;
    // Stores the total time for each frame in milliseconds.
    // Saving individual frame times so we can analyze distribution like 1% low FPS.
    std::vector<double> m_totalFrameTimes;
    // Stores profiling statistics for each stage of the frame.
    std::array<ProfileStageStats, ProfileStage::Count> m_stageStats{{}};
};

} // namespace vox
