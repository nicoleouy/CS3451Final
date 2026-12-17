#version 330 core
layout(std140) uniform camera {
    mat4 projection, view, pvm, ortho;
    vec4 position;
};
// TexAlpha binds the scene lights for every mesh.
struct light
{
    ivec4 att;
    vec4 pos;
    vec4 dir;
    vec4 amb;
    vec4 dif;
    vec4 spec;
    vec4 atten;
    vec4 r;
};
layout(std140) uniform lights
{
    vec4 amb;
    ivec4 lt_att;   // lt_att[0] = number of lights
    light lt[4];
};

in vec3 worldPos;
in vec3 worldNormal;
in float height;
in float pulse;
out vec4 frag_color;

void main() {
    vec3 V = normalize(position.xyz - worldPos);
    float rim = pow(1.0 - clamp(abs(dot(normalize(worldNormal), V)), 0.0, 1.0), 2.0);
    float bell = smoothstep(0.55, 0.78, height);
    vec3 color = mix(vec3(0.02, 0.56, 1.0), vec3(0.02, 0.96, 0.86), bell);
    color = mix(color, vec3(0.32, 1.0, 1.0), rim);
    color *= 1.75 * (0.96 + 0.15 * pulse + 0.08 * clamp(amb.g, 0.0, 1.0));
    float dist = length(position.xyz - worldPos);
    vec3 absorb = vec3(0.030, 0.10, 0.07);
    vec3 transmit = exp(-absorb * dist);
    vec3 fogColor = vec3(0.02, 0.10, 0.16);
    color = color * transmit + fogColor * (1.0 * transmit);
    color += vec3(0.12, 0.82, 0.88) * transmit * (0.28 + 0.62 * rim + 0.16 * bell) * (1.0 + 0.2 * pulse);
    frag_color = vec4(color, 0.86 - 0.22 * bell + 0.24 * rim);
}
