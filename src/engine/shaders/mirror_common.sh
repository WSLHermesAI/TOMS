// mirror_common.sh -- what a wet or watery place reflects (docs/engine/34_REALISTIC_ART.md R4): the reflected ray is followed through the
// picture of the frame before (gltf_renderer/rich_pass.h keeps it, with each pixel's distance in its alpha). fs_mesh_rich.sc only.
SAMPLER2D(s_lastFrame, 11);
uniform vec4 u_mirror;       // on, 1: the picture's v goes upwards, its blurred copies, 1 / exposure
uniform vec4 u_mirrorEye;    // where the eye was, -
uniform mat4 u_mirrorMtx;    // world -> that picture's clip space

// Where p was in that picture (uv), and its depth in z (<= 0: behind the eye).
vec3 mirrorAt(vec3 p)
{
    vec4 c = mul(u_mirrorMtx, vec4(p, 1.0));
    vec2 uv = c.xy / max(c.w, 1e-3) * 0.5 + vec2_splat(0.5);
    if (u_mirror.y < 0.5) uv.y = 1.0 - uv.y;
    return vec3(uv, c.w);
}

// rgb: the light from there, a: how sure it is (0: the ray met nothing the picture shows)
vec4 mirrored(vec3 from, vec3 dir, float rough, vec2 pixel)
{
    if (u_mirror.x < 0.5) return vec4_splat(0.0);
    float noise = fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
    float t = 0.04 + 0.03 * noise, before = 0.0;
    bool met = false;
    for (int i = 0; i < 44; i++)
    {
        vec3 p = from + dir * t;
        vec3 at = mirrorAt(p);
        if (at.z <= 0.05 || at.x < 0.0 || at.x > 1.0 || at.y < 0.0 || at.y > 1.0) break;
        float d = length(p - u_mirrorEye.xyz);
        float seen = farOf(texture2DLod(s_lastFrame, at.xy, 0.0).a);
        if (seen < d - 0.01 && seen > d - (t - before) * 2.0 - 0.5) { met = true; break; }
        before = t;
        t = t * 1.115 + 0.02;
    }
    if (!met) return vec4_splat(0.0);
    for (int k = 0; k < 5; k++)   // between the last place before it and the first behind
    {
        float middle = (before + t) * 0.5;
        vec3 p = from + dir * middle;
        float seen = farOf(texture2DLod(s_lastFrame, mirrorAt(p).xy, 0.0).a);
        if (seen < length(p - u_mirrorEye.xyz)) t = middle; else before = middle;
    }
    vec3 end = from + dir * t;
    vec2 uv = mirrorAt(end).xy;
    float off = abs(farOf(texture2DLod(s_lastFrame, uv, 0.0).a) - length(end - u_mirrorEye.xyz));   // it went by behind something: less sure of it, smoothly
    vec3 light = unpackHdr(texture2DLod(s_lastFrame, uv, clamp(rough * 9.0 * min(1.0, t * 0.5 + 0.2), 0.0, 1.0) * u_mirror.z).rgb) * u_mirror.w;
    vec2 edge = smoothstep(vec2_splat(0.0), vec2_splat(0.09), min(uv, vec2_splat(1.0) - uv));
    return vec4(light, edge.x * edge.y * (1.0 - smoothstep(9.0, 16.0, t)) * (1.0 - smoothstep(0.1 + 0.02 * t, 0.5 + 0.06 * t, off)));
}
