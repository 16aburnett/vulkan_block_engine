#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragPosition;

struct PointLight {
    vec4 position; // w is unused
    vec4 color; // w is intensity
};
const int MAX_POINT_LIGHTS = 16;
layout(set = 0, binding = 0) uniform GlobalUbo {
    mat4 projection;
    mat4 view;
    mat4 inverseView;
    vec4 ambientLightColor; // w is intensity
    PointLight pointLights[MAX_POINT_LIGHTS];
    int numPointLights;
} ubo;

void main() {
    fragColor = color;
    fragPosition = position;
    gl_Position = ubo.projection * ubo.view * vec4(position, 1.0);
}