#pragma once

#include <cstdint>

namespace vox {

/**
 * Pythagorean theorem without the square root.
 * Square roots can be slow so this can be used where the
 * squared value is good enough, like checking if a point is within
 * a radius squared.
 * r^2 > (x2 - x1)^2 + (y2 - y1)^2
 * @note returns int64 since squaring grows fast and may overflow int32
 */
int64_t distanceSquared (int x1, int y1, int x2, int y2);

} // namespace vox