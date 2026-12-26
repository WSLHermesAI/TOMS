$input v_texcoord0, v_color0, v_solid

// The finishing pass (post_pass.h, docs/gameplay/39_TOWN_3D.md §9.3): the scene's bright picture with its glow, then once for the whole
// picture the colour grading, ACES tone mapping, darker corners and the screen's encoding.
#include <bgfx_shader.sh>
#include "finish_common.sh"

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_glow, 1);
SAMPLER2D(s_shade, 2);
uniform vec4 u_postParams;   // -, 1: with the contact shading, the glow's strength, 1: write sRGB
uniform vec4 u_postGrade;    // saturation, contrast, darker corners, -
uniform vec4 u_postTint;     // rgb: the light's colour x this

void main()
{
    vec2 uv = v_texcoord0;
    vec3 c = unpackHdr(texture2DLod(s_tex, uv, 0.0).rgb);
    if (u_postParams.y > 0.5)   // less of it on what the sun shines on: it takes the sky's light, not the sun's
    {
        float shade = texture2DLod(s_shade, uv, 0.0).r;
        float bright = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)) - 0.25, 0.0, 1.0);
        c *= mix(shade, 1.0, 0.55 * bright);
    }
    c += texture2DLod(s_glow, uv, 0.0).rgb * u_postParams.z;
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
