#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragPositionWorldSpace;
layout(location = 2) in vec3 fragNormalWorldSpace;
layout(location = 3) in vec2 fragTexCoord;
layout(location = 4) flat in uint fragTextureId;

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

layout(set = 1, binding = 0) uniform sampler2DArray texSampler;

// Push constants
layout(push_constant) uniform PushConstants {
    mat4 modelMatrix;
    mat4 normalMatrix;
} pushConstants;

void main() {
    // vec3 ambientLight = ubo.ambientLightColor.rgb * ubo.ambientLightColor.w;
    // // Note: remember to normalize the normal vector as that gets interpolated across the fragment
    // vec3 specularLight = vec3(0.0);
    // vec3 surfaceNormal = normalize(fragNormalWorldSpace);
    // vec3 diffuseLight = vec3(0.0);

    // vec3 cameraPosition = vec3(ubo.inverseView[3]);
    // vec3 viewDirection = normalize(cameraPosition - fragPositionWorldSpace);

    // for (int i = 0; i < ubo.numPointLights; ++i) {
    //     PointLight light = ubo.pointLights[i];
    //     vec3 directionToLight = light.position.xyz - fragPositionWorldSpace;
    //     // Using the inverse square law for light attenuation
    //     // attentuation = 1 / distance^2
    //     // Note: dot product of a vector with itself gives the squared length of the vector
    //     float attenuation = 1.0 / dot(directionToLight, directionToLight);
    //     vec3 directionToLightNormalized = normalize(directionToLight);
    //     float cosAngIncidence = max(dot(surfaceNormal, directionToLightNormalized), 0);
    //     vec3 lightColor = light.color.rgb * light.color.w * attenuation;
    //     diffuseLight += lightColor * cosAngIncidence;
    //     // Specular lighting (Blinn-Phong)
    //     vec3 halfVector = normalize(directionToLightNormalized + viewDirection);
    //     float blinnTerm = dot(surfaceNormal, halfVector);
    //     // Clamp the Blinn-Phong term to the range [0, 1] for the case when both viewer and light are on the opposite side of the surface
    //     blinnTerm = clamp(blinnTerm, 0.0, 1.0);
    //     blinnTerm = pow(blinnTerm, 512.0); // Specular exponent
    //     specularLight += lightColor * blinnTerm;
    // }
    // // This is the color to control specular light highlights
    // // You might only want to change this for metallic materials like gold
    // vec3 specularControlColor = fragColor;
    // outColor = vec4(ambientLight * fragColor + diffuseLight * fragColor + specularLight * specularControlColor, 1.0);
    vec4 color = texture(texSampler, vec3(fragTexCoord.xy, fragTextureId));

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

    // Discard transparent fragments
    if (color.a < 0.1) {
        discard;
    }

    outColor = color;
}
