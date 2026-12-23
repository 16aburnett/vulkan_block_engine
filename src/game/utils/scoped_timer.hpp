#pragma once

#include "frame_profiler.hpp"
#include "timer.hpp"

namespace vox {

class ScopedTimer {
public:
    ScopedTimer(FrameProfiler& profiler, ProfileStage stage)
        : profiler(profiler), stage(stage) {
        timer.start();
    }

    ~ScopedTimer() {
        timer.stop();
        profiler.record(stage, timer.getMilliseconds());
    }

private:
    FrameProfiler& profiler;
    ProfileStage stage;
    Timer timer;
};

} // namespace vox