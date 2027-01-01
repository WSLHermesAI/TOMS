$input v_texcoord0, v_color0, v_solid

// The light in the air (gltf_renderer/rich_pass.h, docs/engine/34_REALISTIC_ART.md R6), half the scene's size: from the eye to what each
// pixel shows, how much of the way the sun shines on (its shadow maps and the leaves say where), and the glow round the fires.
#include <bgfx_shader.sh>
#include "finish_common.sh"
#include "leaf_common.sh"

SAMPLER2D(s_tex, 0);
SAMPLER2DSHADOW(s_shadowMap, 5);
uniform mat4 u_shaftMtx;         // clip -> world
uniform vec4 u_shaftEye;         // the eye, 1: v upwards
uniform vec4 u_shaftParams;      // how thick the air is for the sun, for the fires (a metre's share), how far it is followed (metres), how fast it thins with the height
uniform vec4 u_camPos;           // -, exposure
uniform vec4 u_lightPos[4];
uniform vec4 u_lightDirs[4];
uniform vec4 u_lightColors[4];
uniform vec4 u_lightCount;
uniform mat4 u_shadowMtx[24];
uniform vec4 u_shadowRect[24];
uniform vec4 u_sunAreas;

float sunAt(vec3 p)
{
    float lit = 1.0;   // (one way out: a return inside the loop is an error in D3D)
#if !BGFX_SHADER_LANGUAGE_ESSL
    if (u_lightColors[0].w >= 0.0 && u_lightCount.w > 0.5)
    {
        int areas = u_sunAreas.x > 1.5 ? 3 : 1;
        for (int k = 0; k < 3; k++)
        {
            if (k >= areas) break;
            vec4 sc = mul(u_shadowMtx[k], vec4(p, 1.0));
            vec3 q = sc.xyz / sc.w;
            vec4 rect = u_shadowRect[k];
            if (q.x > rect.x && q.x < rect.z && q.y > rect.y && q.y < rect.w && q.z > 0.0 && q.z < 1.0)
            {
                lit = shadow2D(s_shadowMap, vec3(q.xy, q.z - 0.0005));
                break;
            }
        }
    }
#endif
    return lit;
}

// A point light's glow along the way: the sum of 1 / distance^2 from the eye to `far`
float glowOf(vec3 eye, vec3 dir, float far, vec3 at)
{
    vec3 to = at - eye;
    float along = dot(to, dir);
    float off = sqrt(max(dot(to, to) - along * along, 0.0) + 0.05);
    return (atan((far - along) / off) + atan(along / off)) / off;
}

void main()
{
    vec2 uv = v_texcoord0;
    vec2 ndc = vec2(uv.x * 2.0 - 1.0, u_shaftEye.w > 0.5 ? uv.y * 2.0 - 1.0 : 1.0 - uv.y * 2.0);
    vec4 far4 = mul(u_shaftMtx, vec4(ndc, 1.0, 1.0));
    vec3 eye = u_shaftEye.xyz;
    vec3 dir = normalize(far4.xyz / far4.w - eye);
    float seen = farOf(texture2DLod(s_tex, uv, 0.0).a);
    float far = min(seen, u_shaftParams.z);
    vec3 toSun = -u_lightDirs[0].xyz;
    vec3 light = vec3_splat(0.0);
    if (u_shaftParams.x > 0.0)
    {
        float noise = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        float part = far / 20.0, sum = 0.0;
        for (int i = 0; i < 20; i++)
        {
            vec3 p = eye + dir * ((float(i) + noise) * part);
            sum += sunAt(p) * leafAt(p, toSun) * exp(-max(p.y, 0.0) * u_shaftParams.w);
        }
        float c = dot(dir, toSun);
        float phase = 0.28 + 0.72 * 0.64 / pow(max(1.36 - 1.2 * c, 0.05), 1.5) * 0.35;   // brightest when the eye looks toward the sun
        light = u_lightColors[0].rgb * (sum * part * u_shaftParams.x * phase);
    }
    for (int k = 1; k < 4; k++)
        if (float(k) < u_lightCount.x && u_lightPos[k].w > 0.5)
            light += u_lightColors[k].rgb * (glowOf(eye, dir, min(seen, 60.0), u_lightPos[k].xyz) * u_shaftParams.y);
    gl_FragColor = vec4(light * u_camPos.w, 1.0);
}
