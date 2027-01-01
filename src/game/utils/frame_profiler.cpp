#include "frame_profiler.hpp"

#include <iostream>
#include <print>

using namespace std::chrono_literals;

namespace vox {

std::ostream& operator<<(std::ostream& os, ProfileStage s) {
    return os << to_string(s);
}

FrameProfiler::FrameProfiler() {
    m_lastPrintTime = std::chrono::high_resolution_clock::now();
}

FrameProfiler::~FrameProfiler() {}

void FrameProfiler::recordFrameTime(double timeMs) {
    m_totalFrameTimes.push_back(timeMs);
}

void FrameProfiler::record(ProfileStage stage, double timeMs, uint32_t elements) {
    m_stageStats[stage].sumMs += timeMs;
    bool isMax = false;
    if (timeMs >= m_stageStats[stage].maxMs) {
        m_stageStats[stage].maxMs = timeMs;
        isMax = true;
    }
    m_stageStats[stage].count += 1;
    if (elements > 0) {
        m_stageStats[stage].nonZeroElementSamples += 1;
        m_stageStats[stage].sumElements += elements;
        m_stageStats[stage].maxElements = std::max(m_stageStats[stage].maxElements, elements);
        if (m_stageStats[stage].minElements == 0 || elements < m_stageStats[stage].minElements)
            m_stageStats[stage].minElements = elements;
        if (isMax)
            m_stageStats[stage].elemAtMax = elements;
        m_stageStats[stage].sumMsPerElement += timeMs / elements;
        m_stageStats[stage].maxMsPerElement = std::max(m_stageStats[stage].maxMsPerElement, timeMs / elements);
    }
}

void FrameProfiler::update() {
    // Ensure 1 second has passed to print profiling data
    auto now = std::chrono::high_resolution_clock::now();
    if (now - m_lastPrintTime < 1s)
        return;

    // Calculate metrics
    double frameSumMs = 0.0;
    double frameMaxMs = 0.0;
    for (int i = 0; i < m_totalFrameTimes.size(); ++i) {
        frameSumMs += m_totalFrameTimes[i];
        frameMaxMs = std::max(m_totalFrameTimes[i], frameMaxMs);
    }
    double frameAveMs = frameSumMs / m_totalFrameTimes.size();
    double frameAveFPS = m_totalFrameTimes.size() / frameSumMs * 1000.0;
    double frameMinFPS = frameMaxMs == 0.0 ? 0.0 : 1000.0 / frameMaxMs;

    // Print profiling information
    std::println("FPS: {:.1f} avg, {:.1f} min | Frame: {:.2f} ms avg, {:.2f} ms max",
                 frameAveFPS,
                 frameMinFPS,
                 frameAveMs,
                 frameMaxMs
    );

    std::println("   {:<20} {:>7} {:>7} {:>7} {:>6} {:>9} {:>9} {:>8} {:>10} {:>10}",
        "Stage", "Avg(ms)", "Max(ms)", "%Frame", "Count", "Avg(Elem)", "Max(Elem)", "Elem@Max", "Avg(Ms/El)", "Max(Ms/El)");
    for (int i = 0; i < static_cast<int>(ProfileStage::Count); ++i) {
        ProfileStage stage = static_cast<ProfileStage>(i);
        auto& stageStats = m_stageStats[stage];
        double aveMs = stageStats.count == 0 ? 0.0 : stageStats.sumMs / stageStats.count;
        double percentOfFrame = aveMs / frameAveMs * 100.0;
        // GPU frame is asynchronous, so we don't calculate its percentage of the frame.
        if (stage == ProfileStage::GPUFrame)
            std::println(
            "   {:<20} {:>7.2f} {:>7.2f} {:>7} {:>6d} {:>9} {:>9} {:>8} {:>10.2f} {:>10.2f}",
                to_string(stage),
                aveMs,
                stageStats.maxMs,
                "-",
                stageStats.count,
                0,
                0,
                0,
                0.0,
                0.0
            );
        else
            std::println(
            "   {:<20} {:>7.2f} {:>7.2f} {:>6.2f}% {:>6d} {:>9} {:>9} {:>8} {:>10.2f} {:>10.2f}",
                to_string(stage),
                aveMs,
                stageStats.maxMs,
                percentOfFrame,
                stageStats.count,
                stageStats.nonZeroElementSamples == 0 ? 0 : stageStats.sumElements / stageStats.nonZeroElementSamples,
                stageStats.maxElements,
                stageStats.elemAtMax,
                stageStats.nonZeroElementSamples == 0 ? 0.0 : stageStats.sumMsPerElement / stageStats.nonZeroElementSamples,
                stageStats.maxMsPerElement
            );
    }

    // Reset counters
    m_totalFrameTimes.clear();
    for (auto& stats : m_stageStats) {
        stats = {};
    }
    m_lastPrintTime = now;
}

} // namespace vox