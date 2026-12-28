#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTex;
uniform mat4 viewProj, model;
uniform mat3 normalMatrix;
out vec3 worldPos; out vec3 normal; out vec2 uv;
void main() {
    vec4 p = model * vec4(aPos, 1.0);
    worldPos = p.xyz; normal = normalMatrix * aNormal; uv = aTex;
    gl_Position = viewProj * p;
}
