#include "utils.hpp"

namespace vox {

int64_t distanceSquared (int x1, int y1, int x2, int y2) {
    const int64_t dx = x2 - x1;
    const int64_t dy = y2 - y1;
    return dx * dx + dy * dy;
}

} // namespace vox