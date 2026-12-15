#version 330 core

/*default camera matrices. do not modify.*/
layout(std140) uniform camera {
    mat4 projection;
    mat4 view;
    mat4 pvm;
    mat4 ortho;
    vec4 position;
};

uniform mat4 model;
uniform float iTime;

layout(location = 0) in vec4 pos;
layout(location = 1) in vec4 v_color;
layout(location = 2) in vec4 normal;
layout(location = 3) in vec4 uv;
layout(location = 4) in vec4 tangent;

out vec3 vtx_position;         // world space (after bending)
out vec3 vtx_model_position;   // model space (before bending)

void main()
{
    vec3 p = pos.xyz;

    // Per-fish phase from the fish's world position, so a school isn't in sync
    float phase = length(model[0].xyz) * 60.0;
    // 0 at the nose (x = 0.5), 1 at the tail tip (x = -0.55)
    float tailWeight = clamp((0.5 - p.x) / 1.05, 0.0, 1.0);
    float amp = 0.12 * tailWeight * tailWeight;

    // Travelling wave from head to tail
    p.z += amp * sin(7.0 * p.x + 9.0 * iTime + phase);

    vec4 worldPos = model * vec4(p, 1.0);

    vtx_model_position = pos.xyz;
    vtx_position = worldPos.xyz;

    gl_Position = pvm * worldPos;
}