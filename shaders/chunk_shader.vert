#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoord;
layout(location = 3) in uint textureId;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragPositionWorldSpace;
layout(location = 2) out vec3 fragNormalWorldSpace;
layout(location = 3) out vec2 fragTexCoord;
// Needs to be flat to prevent interpolation between vertices
layout(location = 4) flat out uint fragTextureId;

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

layout(push_constant) uniform PushConstants {
    mat4 modelMatrix;
    mat4 normalMatrix;
} pushConstants;

void main() {
    vec4 positionWorldSpace = pushConstants.modelMatrix * vec4(position, 1.0);
    gl_Position = ubo.projection * ubo.view * positionWorldSpace;
    fragPositionWorldSpace = positionWorldSpace.xyz;
    // fragNormalWorldSpace = normalize(mat3(pushConstants.normalMatrix) * getNormalFromId(normalId));
    // fragColor = getColorFromTextureId(textureId);
    // const float tileSize = 16.0;
    // const float atlasWidthPixels = 160.0;
    // const float atlasHeightPixels = 320.0;
    // const float atlasWidthIndices = atlasWidthPixels / tileSize;
    // const float atlasHeightIndices = atlasHeightPixels / tileSize;
    // const float texCoordBaseX = mod(float(textureId), atlasWidthIndices);
    // const float texCoordBaseY = floor(float(textureId) / atlasWidthIndices);
    fragTexCoord = texCoord;
    fragTextureId = textureId;
}