#include "keyboard_movement_controller.hpp"

#include <limits>

namespace vox {

void KeyboardMovementController::moveInPlaneXZ(GLFWwindow* window, float deltaTime, VoxGameObject& gameObject, VoxCamera* camera, DebugState& debugState) {
    glm::vec3 rotate{0.0f};
    if (glfwGetKey(window, keys.lookRight) == GLFW_PRESS) rotate.y -= 1.f;
    if (glfwGetKey(window, keys.lookLeft ) == GLFW_PRESS) rotate.y += 1.f;
    if (glfwGetKey(window, keys.lookUp   ) == GLFW_PRESS) rotate.x += 1.f;
    if (glfwGetKey(window, keys.lookDown ) == GLFW_PRESS) rotate.x -= 1.f;

    // Ensure we only apply rotation if there is a significant input to avoid division by zero
    if (glm::dot(rotate, rotate) > std::numeric_limits<float>::epsilon()) {
        gameObject.transform.rotation += lookSpeed * deltaTime * glm::normalize(rotate);
    }

    // Limit pitch values between about +/- 85ish degrees
    gameObject.transform.rotation.x = glm::clamp(gameObject.transform.rotation.x, -1.5f, 1.5f);
    gameObject.transform.rotation.y = glm::mod(gameObject.transform.rotation.y, glm::two_pi<float>());

    float yaw = gameObject.transform.rotation.y;
    const glm::vec3 forwardDir{sin(yaw), 0.f, cos(yaw)};
    const glm::vec3 rightDir{forwardDir.z, 0.f, -forwardDir.x};
    const glm::vec3 upDir{0.f, 1.f, 0.f};

    glm::vec3 moveDir{0.f};
    if (glfwGetKey(window, keys.moveForward ) == GLFW_PRESS) moveDir -= forwardDir;
    if (glfwGetKey(window, keys.moveBackward) == GLFW_PRESS) moveDir += forwardDir;
    if (glfwGetKey(window, keys.moveRight   ) == GLFW_PRESS) moveDir += rightDir;
    if (glfwGetKey(window, keys.moveLeft    ) == GLFW_PRESS) moveDir -= rightDir;
    if (glfwGetKey(window, keys.moveUp      ) == GLFW_PRESS) moveDir += upDir;
    if (glfwGetKey(window, keys.moveDown    ) == GLFW_PRESS) moveDir -= upDir;
    
    bool isSprinting = false;
    bool isSuperSprinting = false;
    if (glfwGetKey(window, keys.sprint      ) == GLFW_PRESS) isSprinting = true;
    if (glfwGetKey(window, keys.superSprint ) == GLFW_PRESS) isSuperSprinting = true;

    // Handle toggle keys for debug features
    // FIXME: These need to use a key callback, otherwise these toggle repeatedly while the key is held down
    if (glfwGetKey(window, keys.freeze) == GLFW_PRESS) {
        debugState.freezeFrustum = !debugState.freezeFrustum;
        if (debugState.freezeFrustum) {
            debugState.frozenFrustum = camera->calculateFrustum();
            debugState.frozenInvViewProjMatrix = glm::inverse(camera->getProjection() * camera->getView());
        }
    }

    if (glfwGetKey(window, keys.showSubchunkAABBs) == GLFW_PRESS) {
        debugState.showSubchunkAABBs = !debugState.showSubchunkAABBs;
    }

    if (glfwGetKey(window, keys.showDebug) == GLFW_PRESS) {
        debugState.showDebug = !debugState.showDebug;
    }

    // Ensure we only apply movement if there is a significant input to avoid division by zero
    if (glm::dot(moveDir, moveDir) > std::numeric_limits<float>::epsilon()) {
        gameObject.transform.translation += (isSuperSprinting ? superSprintSpeed : (isSprinting ? sprintSpeed : moveSpeed)) * deltaTime * glm::normalize(moveDir);
    }
}

} // namespace vox