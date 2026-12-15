#version 330 core

/*default camera matrices. do not modify.*/
layout(std140) uniform camera
{
    mat4 projection;
    mat4 view;
    mat4 pvm;
    mat4 ortho;
    vec4 position;
};

/* set light ubo. do not modify.*/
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

in vec3 vtx_position;         // world space
in vec3 vtx_model_position;   // model space

uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;

out vec4 frag_color;

void main()
{
    vec3 p = vtx_position;
    vec3 e = position.xyz;
    vec3 V = normalize(e - p);

    // Flat per-triangle normal from screen-space derivatives
    vec3 N = normalize(cross(dFdx(p), dFdy(p)));
    if (dot(N, V) < 0.0) N = -N;   // fins are visible from both sides

    // Countershading: dark back, pale belly
    float h = clamp(vtx_model_position.y / 0.2 * 0.5 + 0.5, 0.0, 1.0);
    vec3 base = mix(kd * 1.3, kd * 0.45, h);

    // Phong with every scene light
    vec3 color = ka * base;
    for (int i = 0; i < lt_att[0]; i++) {
        vec3 L = normalize(lt[i].pos.xyz - p);
        vec3 R = reflect(-L, N);
        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(R, V), 0.0), shininess);
        color += base * lt[i].dif.rgb * diff + ks * lt[i].spec.rgb * spec;
    }

    float dist = length(e - p);
    vec3 absorb = vec3(0.30, 0.10, 0.07);
    vec3 transmit = exp(-absorb * dist);
    vec3 fogColor = vec3(0.02, 0.10, 0.16);   // slightly darker than the background
    color = color * transmit + fogColor * (1.0 - transmit);

    frag_color = vec4(color, 1.0);
}