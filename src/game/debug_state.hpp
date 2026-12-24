#pragma once

#include "../engine/vox_camera.hpp"

#include <glm/glm.hpp>

namespace vox {

struct DebugState {
    bool showDebug = false;
    bool showFrustum = true;
    bool showSubchunkAABBs = false;
    bool freezeFrustum = false;
    Frustum frozenFrustum{};
    glm::mat4 frozenInvViewProjMatrix{1.0f};
};

} // namespace vox
