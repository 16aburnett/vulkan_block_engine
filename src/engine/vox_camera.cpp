#include "vox_camera.hpp"

#include <cassert>
#include <limits>

namespace vox {

// void VoxCamera::setOrthographicProjection(float left, float right, float top, float bottom, float near, float far) {
       // Set up an orthographic projection matrix with a left-handed coordinate system and +Z forward, -Y up
//     projectionMatrix = glm::mat4{1.0f};
//     projectionMatrix[0][0] = 2.f / (right - left);
//     projectionMatrix[1][1] = 2.f / (bottom - top);
//     projectionMatrix[2][2] = 1.f / (far - near);
//     projectionMatrix[3][0] = -(right + left) / (right - left);
//     projectionMatrix[3][1] = -(bottom + top) / (bottom - top);
//     projectionMatrix[3][2] = -near / (far - near);
// }

void VoxCamera::setOrthographicProjection(float left, float right, float top, float bottom, float near, float far) {
    // Set up an orthographic projection matrix with a right-handed coordinate system and -Z forward, +Y up
    projectionMatrix = glm::mat4{1.0f};
    projectionMatrix[0][0] = 2.f / (right - left);
    projectionMatrix[1][1] = -2.f / (top - bottom);           // Negated so +Y (top) maps to top of screen (-1 NDC)
    projectionMatrix[2][2] = -1.f / (far - near);             // Negated so -Z (forward) maps into [0, 1] depth
    projectionMatrix[3][0] = -(right + left) / (right - left);
    projectionMatrix[3][1] = (top + bottom) / (top - bottom); // Adjusted sign to match flipped Y
    projectionMatrix[3][2] = -near / (far - near);
}

// void VoxCamera::setPerspectiveProjection(float fovy, float aspect, float near, float far) {
//     // Set up a perspective projection matrix with a left-handed coordinate system and +Z forward, -Y up
//     assert(glm::abs(aspect - std::numeric_limits<float>::epsilon()) > 0.0f);
//     const float tanHalfFovy = tan(fovy / 2.f);
//     projectionMatrix = glm::mat4{0.0f};
//     projectionMatrix[0][0] = 1.f / (aspect * tanHalfFovy);
//     projectionMatrix[1][1] = 1.f / (tanHalfFovy);
//     projectionMatrix[2][2] = far / (far - near);
//     projectionMatrix[2][3] = 1.f;
//     projectionMatrix[3][2] = -(far * near) / (far - near);
// }

void VoxCamera::setPerspectiveProjection(float fovy, float aspect, float near, float far) {
    assert(glm::abs(aspect - std::numeric_limits<float>::epsilon()) > 0.0f);
    const float tanHalfFovy = tan(fovy / 2.f);
    // Set up a perspective projection matrix with a right-handed coordinate system and -Z forward, +Y up
    projectionMatrix = glm::mat4{0.0f};
    projectionMatrix[0][0] = 1.f / (aspect * tanHalfFovy);
    projectionMatrix[1][1] = -1.f / (tanHalfFovy);         // Flips Y so +Y is up
    projectionMatrix[2][2] = -far / (far - near);          // Negated for -Z forward
    projectionMatrix[2][3] = -1.f;                         // Negated for right-handed -Z
    projectionMatrix[3][2] = -(far * near) / (far - near);
}

// void VoxCamera::setViewDirectionLH(glm::vec3 position, glm::vec3 direction, glm::vec3 up) {
//     const glm::vec3 w{glm::normalize(direction)};
//     const glm::vec3 u{glm::normalize(glm::cross(w, up))};
//     const glm::vec3 v{glm::cross(w, u)};

//     viewMatrix = glm::mat4{1.f};
//     viewMatrix[0][0] = u.x;
//     viewMatrix[1][0] = u.y;
//     viewMatrix[2][0] = u.z;
//     viewMatrix[0][1] = v.x;
//     viewMatrix[1][1] = v.y;
//     viewMatrix[2][1] = v.z;
//     viewMatrix[0][2] = w.x;
//     viewMatrix[1][2] = w.y;
//     viewMatrix[2][2] = w.z;
//     viewMatrix[3][0] = -glm::dot(u, position);
//     viewMatrix[3][1] = -glm::dot(v, position);
//     viewMatrix[3][2] = -glm::dot(w, position);

//     inverseViewMatrix = glm::mat4{1.f};
//     inverseViewMatrix[0][0] = u.x;
//     inverseViewMatrix[0][1] = u.y;
//     inverseViewMatrix[0][2] = u.z;
//     inverseViewMatrix[1][0] = v.x;
//     inverseViewMatrix[1][1] = v.y;
//     inverseViewMatrix[1][2] = v.z;
//     inverseViewMatrix[2][0] = w.x;
//     inverseViewMatrix[2][1] = w.y;
//     inverseViewMatrix[2][2] = w.z;
//     inverseViewMatrix[3][0] = position.x;
//     inverseViewMatrix[3][1] = position.y;
//     inverseViewMatrix[3][2] = position.z;
// }

void VoxCamera::setViewDirection(glm::vec3 position, glm::vec3 direction, glm::vec3 up) {
    // Ensure 'up' passed by caller is {0.f, 1.f, 0.f} for +Y up
    const glm::vec3 forward{glm::normalize(direction)};
    const glm::vec3 u{glm::normalize(glm::cross(forward, up))}; // Right (+X)
    const glm::vec3 v{glm::cross(u, forward)};                     // Up (+Y)
    const glm::vec3 w{-forward};                                        // Back (+Z)

    viewMatrix = glm::mat4{1.f};
    viewMatrix[0][0] = u.x;
    viewMatrix[1][0] = u.y;
    viewMatrix[2][0] = u.z;
    viewMatrix[0][1] = v.x;
    viewMatrix[1][1] = v.y;
    viewMatrix[2][1] = v.z;
    viewMatrix[0][2] = w.x;
    viewMatrix[1][2] = w.y;
    viewMatrix[2][2] = w.z;
    viewMatrix[3][0] = -glm::dot(u, position);
    viewMatrix[3][1] = -glm::dot(v, position);
    viewMatrix[3][2] = -glm::dot(w, position);

    inverseViewMatrix = glm::mat4{1.f};
    inverseViewMatrix[0][0] = u.x;
    inverseViewMatrix[0][1] = u.y;
    inverseViewMatrix[0][2] = u.z;
    inverseViewMatrix[1][0] = v.x;
    inverseViewMatrix[1][1] = v.y;
    inverseViewMatrix[1][2] = v.z;
    inverseViewMatrix[2][0] = w.x;
    inverseViewMatrix[2][1] = w.y;
    inverseViewMatrix[2][2] = w.z;
    inverseViewMatrix[3][0] = position.x;
    inverseViewMatrix[3][1] = position.y;
    inverseViewMatrix[3][2] = position.z;
}

void VoxCamera::setViewTarget(glm::vec3 position, glm::vec3 target, glm::vec3 up) {
    setViewDirection(position, target - position, up);
}

// void VoxCamera::setViewYXZLH(glm::vec3 position, glm::vec3 rotation) {
//     const float c3 = glm::cos(rotation.z);
//     const float s3 = glm::sin(rotation.z);
//     const float c2 = glm::cos(rotation.x);
//     const float s2 = glm::sin(rotation.x);
//     const float c1 = glm::cos(rotation.y);
//     const float s1 = glm::sin(rotation.y);
//     const glm::vec3 u{(c1 * c3 + s1 * s2 * s3), (c2 * s3), (c1 * s2 * s3 - c3 * s1)};
//     const glm::vec3 v{(c3 * s1 * s2 - c1 * s3), (c2 * c3), (c1 * c3 * s2 + s1 * s3)};
//     const glm::vec3 w{(c2 * s1), (-s2), (c1 * c2)};
//     viewMatrix = glm::mat4{1.f};
//     viewMatrix[0][0] = u.x;
//     viewMatrix[1][0] = u.y;
//     viewMatrix[2][0] = u.z;
//     viewMatrix[0][1] = v.x;
//     viewMatrix[1][1] = v.y;
//     viewMatrix[2][1] = v.z;
//     viewMatrix[0][2] = w.x;
//     viewMatrix[1][2] = w.y;
//     viewMatrix[2][2] = w.z;
//     viewMatrix[3][0] = -glm::dot(u, position);
//     viewMatrix[3][1] = -glm::dot(v, position);
//     viewMatrix[3][2] = -glm::dot(w, position);

//     inverseViewMatrix = glm::mat4{1.f};
//     inverseViewMatrix[0][0] = u.x;
//     inverseViewMatrix[0][1] = u.y;
//     inverseViewMatrix[0][2] = u.z;
//     inverseViewMatrix[1][0] = v.x;
//     inverseViewMatrix[1][1] = v.y;
//     inverseViewMatrix[1][2] = v.z;
//     inverseViewMatrix[2][0] = w.x;
//     inverseViewMatrix[2][1] = w.y;
//     inverseViewMatrix[2][2] = w.z;
//     inverseViewMatrix[3][0] = position.x;
//     inverseViewMatrix[3][1] = position.y;
//     inverseViewMatrix[3][2] = position.z;
// }

void VoxCamera::setViewYXZ(glm::vec3 position, glm::vec3 rotation) {
    const float c3 = glm::cos(rotation.z);
    const float s3 = glm::sin(rotation.z);
    const float c2 = glm::cos(rotation.x);
    const float s2 = glm::sin(rotation.x);
    const float c1 = glm::cos(rotation.y);
    const float s1 = glm::sin(rotation.y);

    // Standard right-handed YXZ Tait-Bryan rotation matrix
    // At rotation = {0, 0, 0}: u = (1,0,0) right, v = (0,1,0) up, w = (0,0,1) back (-Z is forward)
    const glm::vec3 u{(c1 * c3 + s1 * s2 * s3), (c2 * s3), (c1 * s2 * s3 - c3 * s1)};
    const glm::vec3 v{(c3 * s1 * s2 - c1 * s3), (c2 * c3), (c1 * c3 * s2 + s1 * s3)};
    const glm::vec3 w{(c2 * s1), (-s2), (c1 * c2)};

    viewMatrix = glm::mat4{1.f};
    viewMatrix[0][0] = u.x;
    viewMatrix[1][0] = u.y;
    viewMatrix[2][0] = u.z;
    viewMatrix[0][1] = v.x;
    viewMatrix[1][1] = v.y;
    viewMatrix[2][1] = v.z;
    viewMatrix[0][2] = w.x;
    viewMatrix[1][2] = w.y;
    viewMatrix[2][2] = w.z;
    viewMatrix[3][0] = -glm::dot(u, position);
    viewMatrix[3][1] = -glm::dot(v, position);
    viewMatrix[3][2] = -glm::dot(w, position);

    inverseViewMatrix = glm::mat4{1.f};
    inverseViewMatrix[0][0] = u.x;
    inverseViewMatrix[0][1] = u.y;
    inverseViewMatrix[0][2] = u.z;
    inverseViewMatrix[1][0] = v.x;
    inverseViewMatrix[1][1] = v.y;
    inverseViewMatrix[1][2] = v.z;
    inverseViewMatrix[2][0] = w.x;
    inverseViewMatrix[2][1] = w.y;
    inverseViewMatrix[2][2] = w.z;
    inverseViewMatrix[3][0] = position.x;
    inverseViewMatrix[3][1] = position.y;
    inverseViewMatrix[3][2] = position.z;
}

Frustum VoxCamera::calculateFrustum() {
    Frustum frustum;
    const glm::mat4& m = projectionMatrix * viewMatrix;
    // row3 + row0
    frustum.left   = glm::vec4(m[0][3] + m[0][0], m[1][3] + m[1][0], m[2][3] + m[2][0], m[3][3] + m[3][0]);
    // row3 - row0
    frustum.right  = glm::vec4(m[0][3] - m[0][0], m[1][3] - m[1][0], m[2][3] - m[2][0], m[3][3] - m[3][0]);
    // row3 + row1
    frustum.bottom = glm::vec4(m[0][3] + m[0][1], m[1][3] + m[1][1], m[2][3] + m[2][1], m[3][3] + m[3][1]);
    // row3 - row1
    frustum.top    = glm::vec4(m[0][3] - m[0][1], m[1][3] - m[1][1], m[2][3] - m[2][1], m[3][3] - m[3][1]);
    // row2 (dont need row3)
    frustum.near   = glm::vec4(m[0][2], m[1][2], m[2][2], m[3][2]);
    // row3 - row2
    frustum.far    = glm::vec4(m[0][3] - m[0][2], m[1][3] - m[1][2], m[2][3] - m[2][2], m[3][3] - m[3][2]);

    // Normalize the frustum planes
    frustum.left   /= glm::length(glm::vec3(frustum.left));
    frustum.right  /= glm::length(glm::vec3(frustum.right));
    frustum.bottom /= glm::length(glm::vec3(frustum.bottom));
    frustum.top    /= glm::length(glm::vec3(frustum.top));
    frustum.near   /= glm::length(glm::vec3(frustum.near));
    frustum.far    /= glm::length(glm::vec3(frustum.far));

    return frustum;
}

} // namespace vox
