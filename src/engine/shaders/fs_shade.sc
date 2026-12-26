$input v_texcoord0, v_color0, v_solid

// The contact shading (post_pass.h, docs/gameplay/39_TOWN_3D.md §9.3): how much of the sky's light the things close by take from each
// place, from the distances the scene left in its picture's alpha (1 / (1 + metres), finish_common.sh). Half the scene's size.
#include <bgfx_shader.sh>
#include "finish_common.sh"

SAMPLER2D(s_tex, 0);
uniform vec4 u_postParams;   // the scene's texel xy, how far it reaches (metres), how strong
uniform vec4 u_shadeView;    // clip xy -> the ray at one metre deep: scale xy, offset xy
uniform vec4 u_shadeMore;    // pixels a metre is wide at one metre's distance, gone from here on (metres), 1: v upwards, -

float farAt(vec2 uv) { return farOf(texture2DLod(s_tex, uv, 0.0).a); }

vec3 placeAt(vec2 uv, float d)
{
    vec2 ndc = vec2(uv.x * 2.0 - 1.0, u_shadeMore.z > 0.5 ? uv.y * 2.0 - 1.0 : 1.0 - uv.y * 2.0);
    return normalize(vec3(ndc * u_shadeView.xy + u_shadeView.zw, -1.0)) * d;
}

void main()
{
    vec2 uv = v_texcoord0;
    vec2 t = u_postParams.xy;
    float d = farAt(uv);
    float shade = 0.0;
    if (d < u_shadeMore.y)
    {
        vec3 p = placeAt(uv, d);
        // the surface's direction, from the nearer neighbour on each side (an edge is not a slope)
        float l = farAt(uv - vec2(t.x, 0.0)), r = farAt(uv + vec2(t.x, 0.0)), u = farAt(uv - vec2(0.0, t.y)), b = farAt(uv + vec2(0.0, t.y));
        vec3 dx = abs(l - d) < abs(r - d) ? p - placeAt(uv - vec2(t.x, 0.0), l) : placeAt(uv + vec2(t.x, 0.0), r) - p;
        vec3 dy = abs(u - d) < abs(b - d) ? p - placeAt(uv - vec2(0.0, t.y), u) : placeAt(uv + vec2(0.0, t.y), b) - p;
        vec3 n = normalize(cross(dx, dy));
        if (dot(n, p) > 0.0) n = -n;
        float reach = max(u_postParams.z, d * 0.018);   // (seen from high up: wider, else nothing of it would be left)
        float wide = min(reach * u_shadeMore.x / d, 0.12 / t.y);   // in the scene's pixels
        float turn = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        float r2 = reach * reach;
        for (int i = 0; i < 14; i++)
        {
            float k = (float(i) + 0.5) / 14.0;
            float a = turn + float(i) * 2.3999632;
            vec2 at = uv + vec2(cos(a), sin(a)) * (k * wide) * t;
            vec3 v = placeAt(at, farAt(at)) - p;
            float vv = dot(v, v);
            float f = max(1.0 - vv / r2, 0.0);
            shade += f * f * max(dot(v, n) - 0.004 * d - 0.015, 0.0) / (sqrt(vv) + 0.02);
        }
        shade = shade * (2.6 / 14.0) * u_postParams.w;
        shade *= 1.0 - smoothstep(u_shadeMore.y * 0.55, u_shadeMore.y, d);
    }
    gl_FragColor = vec4(vec3_splat(clamp(1.0 - shade, 0.0, 1.0)), 1.0);
}
