$input v_texcoord0, v_color0, v_solid

// The finishing pass (post_pass.h, docs/gameplay/39_TOWN_3D.md §9.3): the scene's bright picture with its glow, then once for the whole
// picture the colour grading, ACES tone mapping, darker corners and the screen's encoding.
#include <bgfx_shader.sh>
#include "finish_common.sh"

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_glow, 1);
SAMPLER2D(s_shade, 2);
SAMPLER2D(s_shafts, 3);
uniform vec4 u_postParams;   // -, 1: with the contact shading, the glow's strength, 1: write sRGB
uniform vec4 u_postGrade;    // saturation, contrast, darker corners, hot air: how far it bends the picture (of its height; 0: none)
uniform vec4 u_postTint;     // rgb: the light's colour x this, the seconds
uniform vec4 u_postLens;     // the lens: sharp up to (metres), softest from, how soft (of the picture's height; 0: all sharp), 1: with the light in the air
uniform vec4 u_postTexel;    // the scene's texel xy, the half-size picture's

// What is far behind, out of focus. A near thing's pixels are left out, so its outline does not run into it.
vec3 throughLens(vec2 uv, vec4 here, vec2 pixel)
{
    float soft = smoothstep(u_postLens.x, u_postLens.y, farOf(here.a));
    vec3 c = unpackHdr(here.rgb);
    if (soft <= 0.0) return c;
    float wide = soft * u_postLens.z / u_postTexel.y;
    float turn = 6.2831853 * fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
    vec4 sum = vec4(c, 1.0);
    for (int i = 0; i < 14; i++)
    {
        float a = turn + float(i) * 2.3999632;
        vec4 t = texture2DLod(s_tex, uv + vec2(cos(a), sin(a)) * (sqrt((float(i) + 0.5) / 14.0) * wide) * u_postTexel.xy, 0.0);
        float w = smoothstep(u_postLens.x * 0.8, u_postLens.x * 1.1, farOf(t.a));
        sum += vec4(unpackHdr(t.rgb) * w, w);
    }
    return sum.rgb / sum.a;
}

void main()
{
    vec2 uv = v_texcoord0;
    if (u_postGrade.w > 0.0)   // hot air rises over what glows: the glow just below says how much
    {
        float side = u_postTexel.x / u_postTexel.y;   // (a picture's height in its width)
        float hot = dot(texture2DLod(s_glow, uv, 0.0).rgb, vec3(0.6, 0.4, 0.0));
        hot = clamp(hot * 1.5, 0.0, 1.0);
        float t = u_postTint.w;
        vec2 p = vec2(uv.x / side, uv.y) * 34.0;
        vec2 wave = vec2(sin(p.y * 2.1 - t * 5.2 + 1.7 * sin(p.x * 0.9 + t * 1.3)), 0.5 * sin(p.y * 1.3 - t * 3.7 + 2.3 * sin(p.x * 1.1)));
        uv += wave * vec2(side, 1.0) * (hot * u_postGrade.w);
    }
    vec4 here = texture2DLod(s_tex, uv, 0.0);
    vec3 c = u_postLens.z > 0.0 ? throughLens(uv, here, gl_FragCoord.xy) : unpackHdr(here.rgb);
    if (u_postParams.y > 0.5)   // less of it on what the sun shines on: it takes the sky's light, not the sun's
    {
        float shade = texture2DLod(s_shade, uv, 0.0).r;
        float bright = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)) - 0.25, 0.0, 1.0);
        c *= mix(shade, 1.0, 0.55 * bright);
    }
    c += texture2DLod(s_glow, uv, 0.0).rgb * u_postParams.z;
    if (u_postLens.w > 0.5)
    {
        vec2 t = u_postTexel.zw;
        c += (texture2DLod(s_shafts, uv + t * vec2(-1.0, -1.0), 0.0).rgb + texture2DLod(s_shafts, uv + t * vec2(1.0, -1.0), 0.0).rgb +
              texture2DLod(s_shafts, uv + t * vec2(-1.0, 1.0), 0.0).rgb + texture2DLod(s_shafts, uv + t * vec2(1.0, 1.0), 0.0).rgb) * 0.25;
    }
    c *= u_postTint.rgb;
    c = acesCurve(c);
    c = pow(max(c, vec3_splat(0.0)), vec3_splat(1.0 / 2.2));   // graded as the eye sees it
    float g = dot(c, vec3(0.2126, 0.7152, 0.0722));
    c = mix(vec3_splat(g), c, u_postGrade.x);
    c = clamp(c, 0.0, 1.0);
    c = mix(c, c * c * (3.0 - 2.0 * c), u_postGrade.y);
    vec2 q = uv - vec2_splat(0.5);
    c *= 1.0 - u_postGrade.z * smoothstep(0.2, 0.75, dot(q, q) * 1.6);
    c += vec3_splat((fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0);   // no bands in the sky
    c = clamp(c, 0.0, 1.0);
    gl_FragColor = vec4(u_postParams.w > 0.5 ? c : pow(c, vec3_splat(2.2)), 1.0);
}
