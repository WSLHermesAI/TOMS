$input v_texcoord0, v_color0, v_solid

// The glow's way down (post_pass.h): each picture half the one before, 13 taps, so that a small bright point does not flicker as it
// moves. The first one reads the scene's picture and keeps only what is brighter than the threshold.
#include <bgfx_shader.sh>
#include "finish_common.sh"

SAMPLER2D(s_tex, 0);
uniform vec4 u_postParams;   // the source's texel xy, the threshold, 1: the first (the scene's picture)

vec3 at(vec2 uv)
{
    vec3 c = texture2DLod(s_tex, uv, 0.0).rgb;
    return u_postParams.w > 0.5 ? unpackHdr(c) : c;
}

vec3 bright(vec3 c)   // a soft knee below the threshold; a very bright spot weighs less, and never more than 0.9
{
    if (u_postParams.w < 0.5) return c;
    float m = max(c.r, max(c.g, c.b));
    float knee = u_postParams.z * 0.5;
    float soft = clamp(m - u_postParams.z + knee, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee + 1e-4);
    c *= max(soft, m - u_postParams.z) / max(m, 1e-4);
    c /= 1.0 + 0.15 * m;
    float most = max(c.r, max(c.g, c.b));
    return c * min(1.0, 0.9 / max(most, 1e-4));   // a blast is white already: its glow must not hide who it hits
}

void main()
{
    vec2 uv = v_texcoord0;
    vec2 t = u_postParams.xy;
    vec3 mid = at(uv + vec2(-t.x, -t.y)) + at(uv + vec2(t.x, -t.y)) + at(uv + vec2(-t.x, t.y)) + at(uv + vec2(t.x, t.y));
    vec3 cross4 = at(uv + vec2(-2.0 * t.x, 0.0)) + at(uv + vec2(2.0 * t.x, 0.0)) + at(uv + vec2(0.0, -2.0 * t.y)) + at(uv + vec2(0.0, 2.0 * t.y));
    vec3 corner = at(uv + vec2(-2.0 * t.x, -2.0 * t.y)) + at(uv + vec2(2.0 * t.x, -2.0 * t.y))
                + at(uv + vec2(-2.0 * t.x, 2.0 * t.y)) + at(uv + vec2(2.0 * t.x, 2.0 * t.y));
    vec3 c = mid * 0.125 + at(uv) * 0.125 + cross4 * 0.0625 + corner * 0.03125;
    gl_FragColor = vec4(bright(c), 1.0);
}
