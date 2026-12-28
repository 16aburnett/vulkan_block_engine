#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragPositionWorldSpace;
layout(location = 2) in vec3 fragNormalWorldSpace;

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

// Push constants
layout(push_constant) uniform PushConstants {
    mat4 modelMatrix;
    mat4 normalMatrix;
} pushConstants;

void main() {
    // Default blue water color
    vec4 color = vec4(0.1, 0.45, 0.85, 1.0);

    // Distant fog effect
    vec3 fogColor = vec3(0.40, 0.65, 0.90); // matches the sky color
    vec3 cameraPos = ubo.inverseView[3].xyz;
    float dist = length(fragPositionWorldSpace - cameraPos);
    float fogStart = 40.0; // start fading around 60–70% of render distance
    float fogEnd = 150.0;  // hit full sky color at the edge of render distance
    const float maxFog = 0.15;
    float fogFactor = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0) * maxFog;
    color.rgb = mix(color.rgb, fogColor, fogFactor);

    // Shade based on normal (for basic lighting)
    vec3 normal = normalize(fragNormalWorldSpace);
    float intensity = 1.0;
    if (normal.y > 0.5) {
        intensity = 1.0; // Top
    } else if (normal.y < -0.5) {
        intensity = 0.5; // Bottom
    } else if (abs(normal.z) > 0.5) {
        intensity = 0.8; // North / South
    } else if (abs(normal.x) > 0.5) {
        intensity = 0.6; // East / West
    }
    intensity = clamp(intensity, 0.0, 1.0);
    color.rgb *= intensity;

    const float waterTransparency = 0.85;
    outColor = vec4(color.rgb, waterTransparency);
}
