#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragPosition;

layout(location = 0) out vec4 outColor;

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
    outColor = vec4(fragColor, 1.0);
}
