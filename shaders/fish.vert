#version 330 core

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

out vec3 vtx_position;
out vec3 vtx_model_position;

void main()
{
    vec3 p = pos.xyz;

    float phase = length(model[0].xyz) * 60.0;
    float tailWeight = clamp((0.5 - p.x) / 1.05, 0.0, 1.0);
    float amp = 0.12 * tailWeight * tailWeight;

    p.z += amp * sin(7.0 * p.x + 9.0 * iTime + phase);

    vec4 worldPos = model * vec4(p, 1.0);

    vtx_model_position = pos.xyz;
    vtx_position = worldPos.xyz;

    gl_Position = pvm * worldPos;
}