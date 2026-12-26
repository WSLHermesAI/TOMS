$input v_texcoord0, v_color0, v_solid

// The contact shading made smooth (post_pass.h): along one direction, and only over places at about the same distance.
#include <bgfx_shader.sh>
#include "finish_common.sh"

SAMPLER2D(s_tex, 0);    // the shading
SAMPLER2D(s_glow, 1);   // the scene's picture (its distances)
uniform vec4 u_postParams;   // one step xy, -, -

void main()
{
    vec2 uv = v_texcoord0;
    float d = farOf(texture2DLod(s_glow, uv, 0.0).a);
    float sum = texture2DLod(s_tex, uv, 0.0).r;
    float all = 1.0;
    for (int i = -3; i <= 3; i++)
    {
        if (i == 0) continue;
        vec2 at = uv + u_postParams.xy * float(i);
        float w = (1.0 - abs(float(i)) * 0.2) * max(1.0 - abs(farOf(texture2DLod(s_glow, at, 0.0).a) - d) / (0.04 * d + 0.03), 0.0);
        sum += texture2DLod(s_tex, at, 0.0).r * w;
        all += w;
    }
    gl_FragColor = vec4(vec3_splat(sum / all), 1.0);
}
