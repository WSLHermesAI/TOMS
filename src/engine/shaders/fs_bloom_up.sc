$input v_texcoord0, v_color0, v_solid

// The glow's way up (post_pass.h): a smaller picture, softened over 3 x 3 taps, added to the next bigger one.
#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);
uniform vec4 u_postParams;   // the source's texel xy, -, -

vec3 at(vec2 uv) { return texture2DLod(s_tex, uv, 0.0).rgb; }

void main()
{
    vec2 uv = v_texcoord0;
    vec2 t = u_postParams.xy;
    vec3 c = at(uv) * 4.0;
    c += (at(uv + vec2(t.x, 0.0)) + at(uv - vec2(t.x, 0.0)) + at(uv + vec2(0.0, t.y)) + at(uv - vec2(0.0, t.y))) * 2.0;
    c += at(uv + t) + at(uv - t) + at(uv + vec2(t.x, -t.y)) + at(uv + vec2(-t.x, t.y));
    gl_FragColor = vec4(c / 16.0, 1.0);
}
