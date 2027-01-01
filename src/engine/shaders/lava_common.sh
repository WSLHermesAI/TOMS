// lava_common.sh -- what is hot (docs/engine/34_REALISTIC_ART.md section 9): the light a lake of lava throws on everything beside it (every
// shader but the light one), and, for fs_mesh_rich.sc, the glowing cracks of a cooled ground and the lava itself.
SAMPLER2D(s_heat, 13);
uniform vec4 u_heat;      // rgb: its light (linear; 0: none), the height at which it is halved (metres)
uniform vec4 u_heatMap;   // uv = (x, z) * xy + zw: how near lava is, 0..1

// It comes from beside and below: from where the map gets brighter.
vec3 heatLight(vec3 at, vec3 N)
{
    if (u_heat.x + u_heat.y + u_heat.z <= 0.0) return vec3_splat(0.0);
    vec2 uv = at.xz * u_heatMap.xy + u_heatMap.zw;
    vec2 off = u_heatMap.xy * 0.45;
    float near = texture2DLod(s_heat, uv, 0.0).r;
    vec2 way = vec2(texture2DLod(s_heat, uv + vec2(off.x, 0.0), 0.0).r - texture2DLod(s_heat, uv - vec2(off.x, 0.0), 0.0).r,
                    texture2DLod(s_heat, uv + vec2(0.0, off.y), 0.0).r - texture2DLod(s_heat, uv - vec2(0.0, off.y), 0.0).r);
    vec3 L = normalize(vec3(way.x * 3.0, 0.10 - 0.55 * smoothstep(0.1, 0.5, at.y), way.y * 3.0) + vec3(0.0, 1e-4, 0.0));
    float onto = clamp(dot(N, L) * 0.75 + 0.25, 0.0, 1.0);
    return u_heat.rgb * (near * near * onto * exp2(-max(at.y, 0.0) / max(u_heat.w, 0.01)));
}

#if TOMS_RICH
// How hot a place looks, 0 (dark) .. 1 (nearly white), as light
vec3 hotColor(float t)
{
    vec3 c = mix(vec3(0.020, 0.002, 0.001), vec3(0.62, 0.030, 0.004), smoothstep(0.02, 0.35, t));
    c = mix(c, vec3(2.6, 0.42, 0.020), smoothstep(0.30, 0.62, t));
    c = mix(c, vec3(5.6, 1.75, 0.12), smoothstep(0.58, 0.84, t));
    return mix(c, vec3(8.5, 4.6, 0.95), smoothstep(0.82, 1.0, t));
}

// Slow patches over the ground: where the fire under it is near, breathing
float fireUnder(vec2 xz, float seconds)
{
    float a = sin(xz.x * 0.83 + 1.9 * sin(xz.y * 0.41 + 0.7)) + sin(xz.y * 0.97 + 1.6 * sin(xz.x * 0.37 + 2.1));
    float b = sin(xz.x * 2.3 + xz.y * 1.1 + seconds * 0.55) * sin(xz.y * 2.7 - xz.x * 0.8 - seconds * 0.37);
    return clamp(0.5 + 0.25 * a + 0.10 * b, 0.0, 1.0);
}

// Flowing lava: its picture (linear: clouds, veins, crust) carried along a slow current in two copies that take turns, so that it
// never stretches. near: how near the shore (0..1). Returns the light, and in `slope` how it bulges.
vec3 magmaAt(vec2 xz, float near, vec3 values, float seconds, out vec2 slope, out float crust)
{
    vec2 p = xz * values.x;
    vec2 current = texture2D(s_metalRough, p * 0.19 + vec2(0.0007, -0.0005) * seconds).rb - vec2_splat(0.5);
    vec2 flow = vec2(0.11, 0.06) + current * 0.55;
    vec3 a = vec3_splat(0.0);
    vec2 s = vec2_splat(0.0);
    for (int i = 0; i < 2; i++)
    {
        float turn = fract(seconds * values.y + float(i) * 0.5);
        vec2 q = p + flow * (turn - 0.5) + vec2(0.37, 0.61) * float(i);
        float w = 1.0 - abs(2.0 * turn - 1.0);
        vec3 t = texture2D(s_metalRough, q).rgb;
        a += t * w;
        s += vec2(texture2D(s_metalRough, q + vec2(0.006, 0.0)).b - t.b, texture2D(s_metalRough, q + vec2(0.0, 0.006)).b - t.b) * w;
    }
    float fine = texture2D(s_metalRough, p * 2.9 + flow * 0.8 + vec2(0.011, 0.017) * seconds).g;
    float swell = 0.5 + 0.5 * sin(seconds * 0.35 + xz.x * 0.5 + 2.0 * sin(xz.y * 0.33));
    crust = a.b * smoothstep(0.62, 0.36, a.r + 0.07 * swell) * values.z;
    float heat = 0.37 + 0.42 * (a.r - 0.42) * 2.0 + 0.36 * a.g + 0.16 * fine * (0.4 + a.r);
    heat = mix(heat, 0.10 + 0.10 * a.g, crust);
    heat += 0.15 * smoothstep(0.45, 1.0, near) * (0.55 + 0.45 * a.r);
    slope = s * 1.6;
    return hotColor(clamp(heat, 0.0, 1.0));
}
#endif
