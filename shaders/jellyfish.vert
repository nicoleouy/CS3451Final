#version 330 core
layout(std140) uniform camera {
    mat4 projection, view, pvm, ortho;
    vec4 position;
};
uniform mat4 model;
uniform float iTime;
layout(location = 0) in vec4 pos;
layout(location = 2) in vec4 normal;
out vec3 worldPos;
out vec3 worldNormal;
out float height;
out float pulse;

void main() {
    vec3 p = pos.xyz;
    height = p.y / 0.4;
    pulse = sin(2.4 * iTime);
    float bell = smoothstep(0.48, 0.72, height);
    p.xz *= 1.0 - 0.085 * pulse * bell;
    p.y += (p.y - 0.31) * 0.09 * pulse * bell;
    float trail = 1.0 - smoothstep(0.0, 0.68, height);
    float wave = 1.7 * iTime + 7.0 * height;
    p.xz += trail * vec2(0.037 * sin(wave), 0.021 * cos(wave));
    vec4 world = model * vec4(p, 1.0);
    worldPos = world.xyz;
    worldNormal = mat3(model) * normal.xyz;
    gl_Position = pvm * world;
}
