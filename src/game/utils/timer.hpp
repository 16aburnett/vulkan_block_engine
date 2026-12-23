#pragma once

#include <chrono>

namespace vox {

using namespace std::chrono;
typedef time_point<steady_clock, duration<long long, std::ratio<1, 1000000000>>> time_point_t;

/// A super simple timer class
class Timer {
public:
    Timer() = default;
    ~Timer() = default;

    void start() {
        m_start = steady_clock::now();
    }
    void stop() {
        m_end = steady_clock::now();
    }

    double getMilliseconds() {
        return duration_cast<duration<double, std::milli>>(m_end - m_start).count();
    }

private:
    time_point_t m_start;
    time_point_t m_end;
};

} // namespace vox