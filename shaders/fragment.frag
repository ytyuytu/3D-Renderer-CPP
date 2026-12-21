#version 450

const float AMBIENT_STRENGTH = 0.20;
const float DIFFUSE_STRENGTH = 0.80;
const float SPECULAR_STRENGTH = 0.35;
const float SHININESS = 32.0;
const vec3 BASE_COLOR = vec3(0.10, 0.55, 0.95);
const float OBJECT_ALPHA = 1.0;

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 0) out vec4 outColor;
layout(set = 0, binding = 0) uniform Scene {
    mat4 mvp;
    mat4 model;
    vec4 cameraPosition;
    vec4 lightPosition;
} scene;


void main() {
    vec3 N = normalize(worldNormal);
    vec3 L = normalize(scene.lightPosition.xyz - worldPosition);
    vec3 V = normalize(scene.cameraPosition.xyz - worldPosition);
    vec3 R = reflect(-L, N);

    float ambient = AMBIENT_STRENGTH;
    float diffuse = DIFFUSE_STRENGTH * max(dot(N, L), 0.0);
    float specular = SPECULAR_STRENGTH * pow(max(dot(R, V), 0.0), SHININESS);
    vec3 color = BASE_COLOR * (ambient + diffuse) + vec3(specular);

    outColor = vec4(color, OBJECT_ALPHA);
}
