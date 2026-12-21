#version 450
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(set = 0, binding = 0) uniform Scene {
    mat4 mvp;
    mat4 model;
    vec4 cameraPosition;
    vec4 lightPosition;
} scene;
layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
void main() {
    vec4 world = scene.model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = normalize(mat3(scene.model) * inNormal);
    gl_Position = scene.mvp * vec4(inPosition, 1.0);
}
