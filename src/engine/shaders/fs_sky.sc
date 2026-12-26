$input v_worldPos

// The environment picture as the background (vs_sky.sc): exposure, tone mapping and sRGB as fs_mesh.sc.
#include <bgfx_shader.sh>
#include "env_common.sh"
#include "finish_common.sh"
#include "haze_common.sh"

uniform vec4 u_camPos;       // eye xyz, exposure
uniform vec4 u_skyColor;     // -, 1 = write sRGB
uniform vec4 u_groundColor;  // -, 1 = ACES tone mapping, -1 = bright light for the finishing pass
uniform vec4 u_envSky;       // the mip to show (blur), -, -, -

vec3 aces(vec3 x)
{
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main()
{
    vec3 dir = normalize(v_worldPos);
    vec3 color = envSample(dir, u_envSky.x);
    if (u_haze.x > 0.0)
    {
        float s = dot(dir, u_hazeSun.xyz);
        color += u_hazeSunColor.rgb * u_hazeColor.w * (smoothstep(0.99975, 0.9999, s) + 0.02 * pow(max(s, 0.0), 300.0));   // the sun
        color = mix(color, hazeLight(dir), u_haze.w * exp(-max(dir.y, 0.0) * 16.0));                                       // the horizon
    }
    color *= u_camPos.w;
    if (u_groundColor.w > 0.5) color = aces(color);
    if (u_skyColor.w > 0.5) color = pow(max(color, vec3_splat(0.0)), vec3_splat(1.0 / 2.2));
    if (u_groundColor.w < -0.5) color = packHdr(color);
    gl_FragColor = vec4(color, 1.0);
}
