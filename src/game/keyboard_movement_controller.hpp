#pragma once

#include "../engine/vox_camera.hpp"
#include "vox_game_object.hpp"
#include "debug_state.hpp"

namespace vox {

class KeyboardMovementController {
public:
    struct KeyMappings {
        int moveLeft     = GLFW_KEY_A;
        int moveRight    = GLFW_KEY_D;
        int moveForward  = GLFW_KEY_W;
        int moveBackward = GLFW_KEY_S;
        int moveUp       = GLFW_KEY_E;
        int moveDown     = GLFW_KEY_Q;
        int lookLeft     = GLFW_KEY_LEFT;
        int lookRight    = GLFW_KEY_RIGHT;
        int lookUp       = GLFW_KEY_UP;
        int lookDown     = GLFW_KEY_DOWN;
        int sprint       = GLFW_KEY_LEFT_SHIFT;
        int superSprint  = GLFW_KEY_LEFT_CONTROL;
        int freeze       = GLFW_KEY_F;
        int showSubchunkAABBs = GLFW_KEY_G;
        int showDebug    = GLFW_KEY_H;
    };

    void moveInPlaneXZ(GLFWwindow* window, float deltaTime, VoxGameObject& gameObject, VoxCamera* camera, DebugState& debugInfo);

    KeyMappings keys{};
    float moveSpeed{3.0f};
    float sprintSpeed{24.0f};
    float superSprintSpeed{100.0f};
    float lookSpeed{1.5f};

};

} // namespace vox