
#version 330 core

uniform vec2 iResolution;
uniform float iTime;
uniform int iFrame;

in vec3 vtx_pos;
in vec2 vtx_uv;

out vec4 frag_color;

// Noise helpers

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

vec2 hash22(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

// Smooth value noise in [0,1]
float valueNoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);

    float a = hash12(i);
    float b = hash12(i + vec2(1.0, 0.0));
    float c = hash12(i + vec2(0.0, 1.0));
    float d = hash12(i + vec2(1.0, 1.0));

    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// Fractal Brownian motion: several octaves of value noise
float fbm(vec2 p)
{
    float sum = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; i++) {
        sum += amp * valueNoise(p);
        p *= 2.03;
        amp *= 0.5;
    }
    return sum;
}

// Scene pieces

// Straight sunlight shafts fanning out from a point above the surface.
float lightRays(vec2 uv, float aspect, float time)
{
    // Sun sits above the top edge, slightly off-center, drifting very slowly
    vec2 sunPos = vec2(0.55 + 0.03 * sin(time * 0.1), 1.35);

    // Vector from the sun to this pixel (aspect-corrected)
    vec2 d = uv - sunPos;
    d.x *= aspect;

    // Angle from straight down; every pixel on one ray shares this angle
    float angle = atan(d.x, -d.y);

    // Wide soft shafts + narrower detail shafts with random widths.
    // Time moves through the noise's second axis, so shafts
    // brighten, dim, widen and narrow without bending.
    float wide   = valueNoise(vec2(angle * 9.0,        time * 0.12));
    float narrow = valueNoise(vec2(angle * 23.0 + 5.0, time * 0.25));
    float rays = wide * 0.65 + narrow * 0.35;

    // Keep only the brighter parts so there are dark gaps between shafts
    rays = smoothstep(0.45, 0.9, rays);

    // Shafts fade out as they go deeper
    float depth = 1.0 - uv.y;
    float fade = exp(-depth * 1.8);

    // Fade at wide angles so the shafts stay in a cone under the sun
    float cone = 1.0 - smoothstep(0.3, 1.2, abs(angle));

    return rays * fade * cone;
}

// Bright rippling band just under the surface.
float surfaceWaves(vec2 uv, float time)
{
    float wave1 = sin(uv.x * 35.0 + time * 0.8);
    float wave2 = sin(uv.x * 57.0 - time * 0.6);
    float waves = wave1 * 0.5 + wave2 * 0.5;

    // Add noisy ripple detail
    waves += (fbm(vec2(uv.x * 12.0 + time * 0.3, time * 0.2)) - 0.5) * 1.2;

    float surface = exp(-(1.0 - uv.y) * 18.0);
    return clamp(waves * 0.5 + 0.5, 0.0, 1.0) * surface;
}

// Marine snow: small particles drifting down and swaying.
// One layer = one grid of cells, each cell holds at most one particle.
float marineSnowLayer(vec2 p, float time, float scale, float speed, float size)
{
    p *= scale;
    p.y += time * speed;            // drift downward
    p.x += sin(time * 0.3 + p.y * 0.5) * 0.3;  // gentle sway

    vec2 cell = floor(p);
    vec2 local = fract(p);

    // Only ~35% of cells contain a particle
    if (hash12(cell + 17.0) > 0.35) return 0.0;

    vec2 center = 0.2 + 0.6 * hash22(cell);
    float d = length(local - center);

    float twinkle = 0.6 + 0.4 * sin(time * 2.0 + hash12(cell) * 6.28);
    return smoothstep(size, 0.0, d) * twinkle;
}

void main()
{
    vec2 uv = vtx_pos.xy * 0.5 + 0.5;
    float time = iTime;

    // Aspect-corrected coordinates so particles stay round
    float aspect = iResolution.x / max(iResolution.y, 1.0);
    vec2 p = vec2(uv.x * aspect, uv.y);

    // Base water gradient: darker with depth
    vec3 deepWater = vec3(0.015, 0.035, 0.12);
    vec3 shallowWater = vec3(0.08, 0.48, 0.58);
    vec3 color = mix(deepWater, shallowWater, pow(uv.y, 1.5));

    // Slow, murky variation in the water itself
    float murk = fbm(p * 2.5 + vec2(time * 0.02, -time * 0.01));
    color *= 0.85 + 0.3 * murk;

    // Soft glow from the sun overhead
    float sunlight = exp(-pow((uv.x - 0.5) * 2.5, 2.0)) * pow(uv.y, 5.0);
    color += vec3(0.25, 0.48, 0.42) * sunlight;

    // Animated sunlight shafts
    color += vec3(0.25, 0.55, 0.62) * lightRays(uv, aspect, time) * 0.65;

    // Surface shimmer
    color += vec3(0.15, 0.35, 0.38) * surfaceWaves(uv, time) * 0.35;

    // Marine snow: a near (bigger, faster) and a far (smaller, slower) layer
    float snow = 0.0;
    snow += marineSnowLayer(p, time, 14.0, 0.25, 0.10) * 0.6;
    snow += marineSnowLayer(p + 3.7, time, 28.0, 0.12, 0.08) * 0.35;
    // Particles catch more light near the surface
    color += vec3(0.6, 0.8, 0.85) * snow * (0.3 + 0.7 * uv.y);

    // Darken the outer edges
    float vignette = 1.0 - 0.35 * pow(abs(uv.x - 0.5) * 2.0, 2.0);
    color *= vignette;

    frag_color = vec4(color, 1.0);
}