#version 330 core
layout(std140) uniform camera {
    mat4 projection, view, pvm, ortho;
    vec4 position;
};
uniform mat4 model;
in vec3 vtx_model_position;
out vec4 frag_color;

void main() {
    vec2 p = vtx_model_position.xy;
    float r2 = dot(p, p);
    float light = exp(-6.0 * r2) * (1.0 - smoothstep(0.5, 1.0, r2));
    float dist = length(position.xyz - model[3].xyz);
    vec3 transmit = exp(-vec3(0.030, 0.10, 0.07) * dist);
    frag_color = vec4(vec3(0.018, 0.68, 0.72) * transmit * light, 0.0);
}
