#pragma once

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

namespace vox {

// Represents a view frustum for frustum culling purposes.
struct Frustum {
    // The six planes of the frustum in world space
    glm::vec4 left;
    glm::vec4 right;
    glm::vec4 bottom;
    glm::vec4 top;
    glm::vec4 near;
    glm::vec4 far;
};

/**
 * @brief A simple camera class for handling view and projection matrices.
 * @note This camera class uses a right-handed coordinate system with Y-up convention.
 */
class VoxCamera {
public:
    VoxCamera() = default;
    ~VoxCamera() = default;

    void setOrthographicProjection(float left, float right, float top, float bottom, float near, float far);
    void setPerspectiveProjection(float fovy, float aspect, float near, float far);

    // Set the camera's position and orientation using a direction vector.
    void setViewDirection(glm::vec3 position, glm::vec3 direction, glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f));
    // Set the camera's position and orientation to look at a specific target point in space.
    void setViewTarget(glm::vec3 position, glm::vec3 target, glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f));
    // Set the camera's position and orientation using YXZ Euler angles.
    void setViewYXZ(glm::vec3 position, glm::vec3 rotation);

    // Get the camera's view frustum using the Gribb-Hartmann method for extracting frustum planes from the view-projection matrix.
    Frustum calculateFrustum();

    const glm::mat4& getProjection() const { return projectionMatrix; }
    const glm::mat4& getView() const { return viewMatrix; }
    const glm::mat4& getInverseView() const { return inverseViewMatrix; }
    const glm::vec3 getPosition() const { return glm::vec3(inverseViewMatrix[3]); }

private:
    glm::mat4 projectionMatrix{1.0f};
    glm::mat4 viewMatrix{1.0f};
    glm::mat4 inverseViewMatrix{1.0f};

};

} // namespace vox
