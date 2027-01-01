// fs_mesh.sh -- the models' pixels, made into two shaders: fs_mesh.sc (everything) and fs_mesh_lite.sc (TOMS_LITE: a phone's, for
// the solid scenery; docs/engine/27 section 1.4). The light one looks nearly the same and leaves out:
//   discard (cut-out materials, sprites, the see-through cone): with it in the program many GPUs light what is hidden, too;
//   the shine of every light but the first, and of rough things a sharp reflection; 4 shadow taps, not 9;
//   what only other draws use: figures' own light, glass, specular pictures, unlit, the sun's three areas, the debug views.
// cGltfRenderer::sImpl::f_Lite says which draws may have it.
// glTF metallic-roughness PBR (gltf_renderer.cpp, docs/engine/08_GLTF.md):
//   base colour x vertex colour x texture, metal/rough texture (B = metal, G = rough), normal map
//   (with the file's tangents, else a tangent frame from screen-space derivatives), occlusion (R),
//   emissive; alpha mask (discard) / blend; double-sided back faces lit from behind; unlit;
//   KHR_materials_specular / _ior (a dielectric's F0 and F90).
//   Light: up to 4 directional / point / spot lights (GGX, Smith, Schlick; point and spot fall off
//   with 1/d^2 and their range, spots between their cones), each with an optional shadow map in the
//   shadow atlas (3x3 hardware PCF; a point light has 6 tiles, one per cube face). A hemisphere
//   ambient (sky / ground) with an analytic environment BRDF -- or, with an environment picture (image-based lighting,
//   gltf_environment.h), its prefiltered cubemap reflected and its 9 harmonics as the diffuse light. Then exposure,
//   ACES tone mapping, sRGB.
//
//   Fog (docs/gameplay/28_STAGE_FOG.md; off while u_fog.w <= 0): clear around a point on the ground, fading out
//   further away; a tile seen before (s_fogSeen) stays greyed and darker. A pixel deep in the fog is not lit at all.
//
//   OpenGL ES / WebGL2 (BGFX_SHADER_LANGUAGE_ESSL): no shadow lookups. WebGL on Windows runs through
//   ANGLE -> Direct3D, which cannot link this shader with them (the dynamically indexed shadow matrix
//   array): the link fails with an empty log and the game stopped (2026-10-05). GltfRenderer reports
//   no shadow support on that backend, so nothing asks for them there.
#include <bgfx_shader.sh>
#include "env_common.sh"
#include "finish_common.sh"
#include "haze_common.sh"
#if !TOMS_LITE
#include "leaf_common.sh"
#endif
#if TOMS_RICH
#include "mirror_common.sh"
#endif

SAMPLER2D(s_baseColor, 0);
SAMPLER2D(s_metalRough, 1);
SAMPLER2D(s_normalMap, 2);
SAMPLER2D(s_occlusion, 3);
SAMPLER2D(s_emissive, 4);
SAMPLER2DSHADOW(s_shadowMap, 5);
SAMPLER2D(s_specular, 7);        // (6: vs_mesh_animtex's s_animTex)
SAMPLER2D(s_specularColor, 8);
SAMPLER2D(s_fogSeen, 10);        // (9: env_common.sh's s_envMap)

uniform vec4 u_baseColor;        // factor (linear)
uniform vec4 u_pbr;              // metallic, roughness, normal scale, occlusion strength
uniform vec4 u_emissiveCutoff;   // emissive rgb (linear), alpha cutoff (< 0: no mask)
uniform vec4 u_texSet;           // base, metal/rough, normal, occlusion: 0 none, 1 uv0, 2 uv1
uniform vec4 u_texSet2;          // emissive (0 / 1 / 2), unlit, has tangents, debug view (0 lit, 1 normal, 2 base, 3 metal/rough, 4 uv, 5 shadow)
uniform vec4 u_uvTransform;      // KHR_texture_transform: offset xy, scale zw
uniform vec4 u_uvRotation;       // rotation (radians), 1 = the base colour and emissive textures are not sRGB ones: decoded here, softer light 0..1 (a figure),
                                 // the bright window a figure's glossy parts reflect (0: none; docs/gameplay/42 section 5.1); -1: a ground of three kinds, -2: grass
uniform vec4 u_rim;              // rgb: the light along a figure's outline (docs/engine/30; 0: none), w: its own light, x its colours
uniform vec4 u_camPos;           // eye xyz, exposure
uniform vec4 u_lightPos[4];      // xyz position, w type: 0 directional, 1 point, 2 spot
uniform vec4 u_lightDirs[4];     // xyz direction the light shines, w range (0 = infinite)
uniform vec4 u_lightColors[4];   // rgb x intensity, w first shadow tile (-1 = no shadow)
uniform vec4 u_lightSpot[4];     // cos(outer cone), 1 / (cos(inner) - cos(outer)), depth bias, normal offset
uniform vec4 u_lightCount;       // lights, ambient intensity, shadow atlas texel (1 / size), shadows on
uniform mat4 u_shadowMtx[24];    // world -> shadow atlas (uv, depth) per tile
uniform vec4 u_sunAreas;         // the first light's shadow: its maps (1, or 3: near to far), their texels x the first one's (2nd, 3rd)
uniform vec4 u_shadowRect[24];   // the tile's uv rectangle (u0, v0, u1, v1)
uniform vec4 u_skyColor;         // hemisphere top rgb, 1 = write sRGB
uniform vec4 u_groundColor;      // hemisphere bottom rgb, 1 = ACES tone mapping, -1 = bright light for the finishing pass, -2 = and its distance in alpha
uniform vec4 u_matParams;        // double-sided, transmission, specular texture, specular colour texture (0 / 1 / 2)
uniform vec4 u_envSH[9];         // the environment's diffuse light (gltf_environment.h evalSH)
uniform vec4 u_specular;         // KHR_materials_specular: dielectric F0 colour (ior's F0 x colour factor), specular factor
uniform vec4 u_fog;              // the clear point's x, z (world metres), clear radius, faded-out radius (<= 0: no fog)
uniform vec4 u_fogColor;         // the fog's colour (linear), a seen tile's brightness
uniform vec4 u_fogMap;           // the seen map: uv = (x, z) * xy + zw (a texel a tile, a border of never-seen tiles)
uniform vec4 u_fogKind;          // x: 0 a model, 1 a sprite like the floor, 2 a sprite only in sight; y: 1 cheap (a value a tile);
                                 // z: 1 the see-through pass (GltfRenderer::f_DrawSeeThrough), w: its alpha
uniform vec4 u_seeThrough;       // xyz: the point to see (the hero), w: the radius round the eye-to-it line (<= 0: off)

#if TOMS_RICH   // (docs/engine/34_REALISTIC_ART.md R4, R5)
uniform vec4 u_surface;          // 1 wet ground: the water's height (world metres), its picture's relief (metres), how wet the rest is;
                                 // 2 water: how deep where its vertex colour's red is 1 (metres), its waves, its bed's repeats a metre; 3 skin: light under it, its wet coat, -
                                 // 4 embers: how much its cracks glow, how many of them (0..1), 1: a crystal (its vertex colour: r the rock's shade, g the glow inside);
                                 // 5 magma: its picture's repeats a metre, how fast it flows, how much crust (0..1)
uniform vec4 u_surfaceColor;     // the water's colour where it is deep (embers: x their light), the seconds
#endif
#if !TOMS_LITE
#include "lava_common.sh"
#endif

#define PI 3.14159265

// (The varyings are passed in: HLSL has them only as main()'s parameters.)
vec2 uvFor(vec4 uvs, float set)
{
    vec2 uv = set > 1.5 ? uvs.zw : uvs.xy;
    float c = cos(u_uvRotation.x);
    float s = sin(u_uvRotation.x);
    vec2 scaled = uv * u_uvTransform.zw;
    return vec2(c * scaled.x + s * scaled.y, -s * scaled.x + c * scaled.y) + u_uvTransform.xy;
}

// A ground of three kinds (docs/gameplay/39 section 9.9): grass, earth and paving in three textures, how much of each in the
// vertex colour. Where two meet, the brighter stones and blades of one stand out of the other: no straight seam.
// xyz: the colour, w: how much of it is paving.
vec4 groundAt(vec2 uv, vec4 kinds, vec3 at)
{
    // slow patches over the meadow, so that its texture is not seen to repeat
    float slow = 0.5 + 0.25 * (sin(at.x * 0.31 + 1.7 * sin(at.z * 0.17)) + sin(at.z * 0.43 + 1.3 * sin(at.x * 0.23)));
    vec3 grass = texture2D(s_baseColor, uv).rgb;
    vec3 grassWide = texture2D(s_baseColor, vec2(uv.y, -uv.x) * 0.41 + vec2(0.31, 0.17)).rgb;
    grass = mix(grass, grassWide, 0.25 + 0.5 * slow) * mix(vec3(0.66, 0.82, 0.78), vec3(1.30, 1.14, 0.90), slow);
    vec3 earth = texture2D(s_metalRough, uv).rgb;
    vec3 paving = texture2D(s_occlusion, uv * 1.6).rgb;
    float high = dot(sqrt(max(earth, vec3_splat(0.0))), vec3(0.3, 0.6, 0.1)) - 0.5;
    float e = smoothstep(0.36, 0.64, kinds.g + high * 0.55 + (slow - 0.5) * 0.16);
    high = dot(sqrt(max(paving, vec3_splat(0.0))), vec3(0.3, 0.6, 0.1)) - 0.5;
    float p = smoothstep(0.42, 0.58, kinds.r + high * 0.50);
    return vec4(mix(mix(grass, earth, e), paving, p) * kinds.b, p);
}

vec3 toLinear(vec3 c) { return pow(abs(c), vec3_splat(2.2)); }

float D_GGX(float NoH, float a)
{
    float a2 = a * a;
    float f = NoH * NoH * (a2 - 1.0) + 1.0;
    return a2 / (PI * f * f + 1e-7);
}

float V_SmithGGX(float NoV, float NoL, float a)
{
    float a2 = a * a;
    float gv = NoL * sqrt(NoV * NoV * (1.0 - a2) + a2);
    float gl = NoV * sqrt(NoL * NoL * (1.0 - a2) + a2);
    return 0.5 / (gv + gl + 1e-5);
}

vec3 F_Schlick(vec3 f0, vec3 f90, float VoH) { return f0 + (f90 - f0) * pow(1.0 - VoH, 5.0); }

// Karis' analytic approximation of the split-sum environment BRDF (mobile UE4).
vec3 envBRDF(vec3 f0, vec3 f90, float rough, float NoV)
{
    vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022);
    vec4 c1 = vec4(1.0, 0.0425, 1.04, -0.04);
    vec4 r = rough * c0 + c1;
    float a004 = min(r.x * r.x, exp2(-9.28 * NoV)) * r.x + r.y;
    vec2 ab = vec2(-1.04, 1.04) * a004 + r.zw;
    return f0 * ab.x + f90 * ab.y;
}

vec3 hemisphere(vec3 dir) { return mix(u_groundColor.rgb, u_skyColor.rgb, dir.y * 0.5 + 0.5); }

// What a glossy surface reflects: a studio-like sky with a bright horizon over a darker floor (what
// makes metal read as metal), blurring into the plain hemisphere as the surface gets rough.
vec3 environment(vec3 dir, float rough)
{
    vec3 horizon = u_skyColor.rgb * 1.6;
    float y = dir.y;
    vec3 sharp = y >= 0.0 ? mix(horizon, u_skyColor.rgb, sqrt(clamp(y, 0.0, 1.0)))
                          : mix(horizon * 0.45, u_groundColor.rgb * 0.6, sqrt(clamp(-y * 4.0, 0.0, 1.0)));
    return mix(sharp, hemisphere(dir), rough);
}

vec3 directLight(vec3 L, vec3 radiance, vec3 N, vec3 V, vec3 diffuse, vec3 f0, vec3 f90, float a)
{
    vec3 H = normalize(L + V);
    float NoL = clamp(dot(N, L), 0.0, 1.0);
    float NoV = clamp(abs(dot(N, V)), 1e-4, 1.0);
    float NoH = clamp(dot(N, H), 0.0, 1.0);
    float VoH = clamp(dot(V, H), 0.0, 1.0);
    vec3 F = F_Schlick(f0, f90, VoH);
    vec3 spec = D_GGX(NoH, a) * V_SmithGGX(NoV, NoL, a) * F;
    vec3 diff = (1.0 - max(max(F.r, F.g), F.b)) * diffuse / PI;   // KHR_materials_specular: the strongest channel
    // A figure's softer light: it reaches a little round the edge and comes on in a brush-like step; less shine
    float soft = u_uvRotation.z;
    float onto = mix(NoL, smoothstep(-0.25, 0.6, dot(N, L)) * 0.9, soft);
    return (diff * onto + spec * NoL * (1.0 - 0.6 * soft)) * radiance;
}

// 0 = in shadow, 1 = lit; 3x3 taps of hardware 2x2 PCF, kept inside the light's tile.
float shadowAt(vec3 worldPos, int tile, float bias)
{
    vec4 sc = mul(u_shadowMtx[tile], vec4(worldPos, 1.0));
    vec3 p = sc.xyz / sc.w;
    vec4 rect = u_shadowRect[tile];
    if (p.x < rect.x || p.x > rect.z || p.y < rect.y || p.y > rect.w || p.z >= 1.0 || p.z <= 0.0) return 1.0;
    float texel = u_lightCount.z;
    vec2 lo = rect.xy + vec2_splat(texel * 0.5);
    vec2 hi = rect.zw - vec2_splat(texel * 0.5);
    float lit = 0.0;
#if TOMS_LITE   // 4 taps, each a 2x2 blend itself: as wide as the 9
    lit += shadow2D(s_shadowMap, vec3(clamp(p.xy + vec2(-0.75, -0.75) * texel, lo, hi), p.z - bias));
    lit += shadow2D(s_shadowMap, vec3(clamp(p.xy + vec2( 0.75, -0.75) * texel, lo, hi), p.z - bias));
    lit += shadow2D(s_shadowMap, vec3(clamp(p.xy + vec2(-0.75,  0.75) * texel, lo, hi), p.z - bias));
    lit += shadow2D(s_shadowMap, vec3(clamp(p.xy + vec2( 0.75,  0.75) * texel, lo, hi), p.z - bias));
    return lit * 0.25;
#else
    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            vec2 uv = clamp(p.xy + vec2(float(x), float(y)) * texel, lo, hi);
            lit += shadow2D(s_shadowMap, vec3(uv, p.z - bias));
        }
    }
    return lit / 9.0;
#endif
}

#if !TOMS_LITE
// The sun's shadow in areas: the first of them that holds the place, softer edges (5x5 taps), going over into the next at its border.
float areaShadow(vec3 worldPos, vec3 Ng, vec3 L, int first, vec4 ls)
{
    float slope = 1.0 + 3.0 * (1.0 - clamp(dot(Ng, L), 0.0, 1.0));
    float texel = u_lightCount.z;
    float lit = 1.0, left = 1.0;
    for (int k = 0; k < 3; k++)
    {
        float coarse = k == 0 ? 1.0 : k == 1 ? u_sunAreas.y : u_sunAreas.z;
        vec4 sc = mul(u_shadowMtx[first + k], vec4(worldPos + Ng * ls.w * coarse * slope, 1.0));
        vec3 p = sc.xyz / sc.w;
        vec4 rect = u_shadowRect[first + k];
        vec2 middle = (rect.xy + rect.zw) * 0.5;
        vec2 off = abs(p.xy - middle) / (rect.zw - middle);   // 1: at the area's edge
        float in01 = 1.0 - smoothstep(0.86, 0.97, max(off.x, off.y));
        if (k == 2) in01 = max(off.x, off.y) < 0.99 ? 1.0 : 0.0;
        if (left <= 0.0 || in01 <= 0.0 || p.z >= 1.0 || p.z <= 0.0) continue;
        float s = 0.0;
        for (int y = -2; y <= 2; y++)
            for (int x = -2; x <= 2; x++)
                s += shadow2D(s_shadowMap, vec3(p.xy + vec2(float(x), float(y)) * (texel * (k == 0 ? 1.4 : 1.0)), p.z - ls.z * coarse));
        lit += left * in01 * (s / 25.0 - 1.0);
        left *= 1.0 - in01;
    }
    return lit;
}
#endif

// One light's light at this point, with its shadow. Called once per light with constant array indices
// (main()), which keeps the program simple for the WebGL path too.
vec3 shadeLight(vec4 lp, vec4 ld, vec4 lc, vec4 ls, vec3 worldPos, vec3 Ng, vec3 N, vec3 V, vec3 diffuse, vec3 f0, vec3 f90, float a,
                inout float firstShadow)
{
    vec3 L = -ld.xyz;
    float att = 1.0;
    float dist = 1.0;
    if (lp.w > 0.5)   // point / spot
    {
        vec3 toL = lp.xyz - worldPos;
        dist = max(length(toL), 1e-4);
        L = toL / dist;
        att = 1.0 / (dist * dist);
        if (ld.w > 0.0)   // KHR_lights_punctual's smooth range window
        {
            float r = dist / ld.w;
            float w = clamp(1.0 - r * r * r * r, 0.0, 1.0);
            att *= w * w;
        }
        if (lp.w > 1.5)   // spot cone
        {
            float t = clamp((dot(-L, ld.xyz) - ls.x) * ls.y, 0.0, 1.0);
            att *= t * t;
        }
    }
    if (att <= 0.0) return vec3_splat(0.0);
    float lit = 1.0;
#if !BGFX_SHADER_LANGUAGE_ESSL
    if (lc.w >= 0.0 && u_lightCount.w > 0.5)
    {
        int tile = int(lc.w + 0.5);
        if (lp.w > 0.5 && lp.w < 1.5)   // point: the cube face the point is on
        {
            vec3 d = worldPos - lp.xyz;
            vec3 ad = abs(d);
            int face = 0;
            if (ad.x >= ad.y && ad.x >= ad.z) face = d.x > 0.0 ? 0 : 1;
            else if (ad.y >= ad.z) face = d.y > 0.0 ? 2 : 3;
            else face = d.z > 0.0 ? 4 : 5;
            tile += face;
        }
        // Against acne: a normal offset (more where the light grazes the surface) and, for point / spot
        // lights, a step towards the light -- both about a shadow texel in world units, which for a
        // perspective map grows with the distance (a depth-buffer bias would be far too big far away).
        float texelWorld = ls.w * (lp.w > 0.5 ? dist : 1.0);
        // (x3 more at grazing angles: a low-poly curved surface's real facets would shadow its smooth
        // shading near the terminator)
        vec3 at = worldPos + Ng * texelWorld * (1.0 + 3.0 * (1.0 - clamp(dot(Ng, L), 0.0, 1.0)));
        if (lp.w > 0.5) at += L * texelWorld;
#if TOMS_LITE
        lit = shadowAt(at, tile, ls.z);
#else
        lit = lp.w < 0.5 && u_sunAreas.x > 1.5 && tile == 0 ? areaShadow(worldPos, Ng, L, tile, ls) : shadowAt(at, tile, ls.z);
#endif
        if (firstShadow > 1.5) firstShadow = lit;
    }
#endif
#if !TOMS_LITE
    if (lp.w < 0.5) lit *= leafAt(worldPos, L);
    if (lp.w < 0.5 && firstShadow <= 1.5) firstShadow = lit;
#endif
    return directLight(L, lc.rgb * (att * lit), N, V, diffuse, f0, f90, a);
}

// A lamp's light without its shine or a shadow (TOMS_LITE).
vec3 lampLight(vec4 lp, vec4 ld, vec4 lc, vec4 ls, vec3 worldPos, vec3 N, vec3 diffuse)
{
    vec3 L = -ld.xyz;
    float att = 1.0;
    if (lp.w > 0.5)
    {
        vec3 toL = lp.xyz - worldPos;
        float d2 = max(dot(toL, toL), 1e-8);
        L = toL * inversesqrt(d2);
        att = 1.0 / d2;
        if (ld.w > 0.0)
        {
            float r2 = d2 / (ld.w * ld.w);
            float w = clamp(1.0 - r2 * r2, 0.0, 1.0);
            att *= w * w;
        }
        if (lp.w > 1.5)
        {
            float t = clamp((dot(-L, ld.xyz) - ls.x) * ls.y, 0.0, 1.0);
            att *= t * t;
        }
    }
    return diffuse * lc.rgb * (att * clamp(dot(N, L), 0.0, 1.0) * 0.96 / PI);
}

// x: in sight now (0..1), y: seen before (0..1).
vec2 fogAt(vec3 p)
{
    vec2 xz = p.xz;
    if (u_fogKind.y > 0.5) xz = floor(xz) + vec2_splat(0.5);   // cheap: one value a tile, no smooth edge
    float sight = 1.0 - smoothstep(u_fog.z, u_fog.w, length(xz - u_fog.xy));
    float seen = texture2D(s_fogSeen, xz * u_fogMap.xy + u_fogMap.zw).r;
    return vec2(sight, max(seen, sight));
}

// A colour (linear, tone mapped) into the fog: in sight as it is, seen before greyed and darker, else the fog's colour
// (a model) or gone (a sprite: its alpha).
vec4 fogged(vec3 c, float alpha, vec2 f)
{
    if (u_fog.w <= 0.0) return vec4(c, alpha);
    if (u_fogKind.x > 1.5) return vec4(c, alpha * f.x);
    float g = dot(c, vec3(0.299, 0.587, 0.114));
    vec3 seenC = mix(vec3_splat(g), c, 0.35) * u_fogColor.w;
    vec3 r = mix(seenC, c, f.x);
    if (u_fogKind.x > 0.5) return vec4(r, alpha * f.y);
    return vec4(mix(u_fogColor.rgb, r, f.y), alpha);
}

vec3 aces(vec3 x)
{
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

#if TOMS_RICH
// The light all round a place: the environment picture's, or the plain sky and ground.
vec3 lightAround(vec3 N)
{
    if (u_envParams.x < 0.5) return hemisphere(N);
    vec3 n = envDir(N);
    vec3 sum = u_envSH[0].rgb * 0.282095
             + (u_envSH[1].rgb * n.y + u_envSH[2].rgb * n.z + u_envSH[3].rgb * n.x) * 0.488603
             + (u_envSH[4].rgb * (n.x * n.y) + u_envSH[5].rgb * (n.y * n.z) + u_envSH[7].rgb * (n.x * n.z)) * 1.092548
             + u_envSH[6].rgb * (0.315392 * (3.0 * n.z * n.z - 1.0)) + u_envSH[8].rgb * (0.546274 * (n.x * n.x - n.y * n.y));
    return max(sum, vec3_splat(0.0)) * u_envParams.w;
}

// What is seen in a smooth place: the scene where the last picture shows it, else the sky.
vec3 reflectionAt(vec3 at, vec3 dir, float rough, vec2 pixel)
{
    vec3 up = normalize(vec3(dir.x, max(dir.y, 0.02), dir.z));
    vec3 sky = (u_envParams.x > 0.5 ? envSample(up, rough * u_envParams.y) : environment(up, rough)) * u_lightCount.y;
    vec4 m = mirrored(at, up, rough, pixel);
    return mix(sky, m.rgb, m.a);
}

// Two moving pictures of waves over each other: the slope (x, z).
vec2 wavesAt(vec2 xz, float seconds)
{
    vec2 a = texture2D(s_normalMap, xz * 0.43 + vec2(0.021, 0.013) * seconds).xy * 2.0 - 1.0;
    vec2 b = texture2D(s_normalMap, vec2(xz.y, -xz.x) * 0.71 + vec2(-0.017, 0.026) * seconds).xy * 2.0 - 1.0;
    return a + vec2(-b.y, b.x);
}

// The net of light the waves throw on the bed.
float netOfLight(vec2 p, float seconds)
{
    vec2 i = p;
    float c = 1.0;
    for (int n = 0; n < 4; n++)
    {
        float t = seconds * 0.55 * (1.0 - 3.5 / float(n + 1)) + 23.0;
        i = p + vec2(cos(t - i.x) + sin(t + i.y), sin(t - i.y) + cos(t + i.x));
        c += 1.0 / length(vec2(1.25 / sin(i.x + t), 1.25 / cos(i.y + t)));
    }
    c = 1.17 - pow(c / 4.0, 1.4);
    return clamp(pow(abs(c), 8.0), 0.0, 1.5);
}

// Clear water over a bed (its base picture): bent, tinted by its depth, the sky and the scene in it. Its vertex colour: r its depth
// (0..1), g how near the shore.
vec3 waterAt(vec3 at, vec3 V, vec4 kinds, vec2 pixel)
{
    float seconds = u_surfaceColor.w;
    vec2 slope = wavesAt(at.xz, seconds) * u_surface.z;
    vec3 N = normalize(vec3(-slope.x, 1.0, -slope.y));
    float deep = kinds.r * u_surface.y;
    vec3 down = refract(-V, N, 0.75);
    vec2 bed = at.xz + down.xz / max(-down.y, 0.3) * deep;
    vec3 ground = texture2D(s_baseColor, bed * u_surface.w).rgb;
    float firstShadow = 2.0;
    vec3 sun = vec3_splat(0.0), shine = vec3_splat(0.0), within = vec3_splat(0.0);   // within: what the water itself sends back (it comes from all round: a shadow on it is soft)
    vec3 up = vec3(0.0, 1.0, 0.0);
    if (u_lightCount.x > 0.5)
    {
        shine = shadeLight(u_lightPos[0], u_lightDirs[0], u_lightColors[0], u_lightSpot[0], at, up, N, V, vec3_splat(0.0), vec3_splat(0.02), vec3_splat(1.0), 0.008, firstShadow);
        shine = min(shine, u_lightColors[0].rgb * 0.016);   // (a sparkle, not a hole in the picture)
        sun = u_lightColors[0].rgb * (min(firstShadow, 1.0) * clamp(-u_lightDirs[0].y, 0.0, 1.0) / PI);
        within = u_lightColors[0].rgb * ((0.45 + 0.55 * min(firstShadow, 1.0)) * clamp(-u_lightDirs[0].y, 0.0, 1.0) / PI);
    }
    for (int k = 1; k < 4; k++)
        if (float(k) < u_lightCount.x)
        {
            vec3 to = u_lightPos[k].xyz - at;
            float d2 = max(dot(to, to), 0.01);
            vec3 L = to * inversesqrt(d2);
            shine += directLight(L, u_lightColors[k].rgb / d2, N, V, vec3_splat(0.0), vec3_splat(0.02), vec3_splat(1.0), 0.01);
        }
    vec3 around = lightAround(up) * u_lightCount.y;
    float net = netOfLight(bed * 5.5 + slope * 2.0, seconds) * smoothstep(0.0, 0.25, kinds.r);
    vec3 thrown = max(sun, within * 0.55);   // (the net is there in the shade too, fainter)
    vec3 lit = ground * (sun * 0.5 + thrown * (3.4 * net) + around);
    vec3 takes = -log(max(u_surfaceColor.rgb, vec3_splat(0.02))) * 2.6;
    vec3 through = exp(-takes * deep * (1.0 + 1.0 / max(-down.y, 0.3)));
    vec3 color = lit * through + u_surfaceColor.rgb * (within * 0.75 + thrown * (1.5 * net) + around) * (vec3_splat(1.0) - through) * 0.42;
    float facing = clamp(dot(N, V), 0.0, 1.0);
    float F = 0.02 + 0.98 * pow(1.0 - facing, 5.0);
    color = mix(color, reflectionAt(at, reflect(-V, N), 0.02, pixel), F);
    // a thin bright line where it touches the shore, broken by the waves
    float foam = smoothstep(0.78, 1.0, kinds.g + (slope.x + slope.y) * 0.9) * 0.10;
    return mix(color, sun + around, foam) + shine;
}

// Lava: its own light; where a crust floats on it, rock that the sun shines on.
vec3 lavaAt(vec3 at, vec3 V, vec4 kinds)
{
    vec2 slope;
    float crust;
    vec3 color = magmaAt(at.xz, kinds.g, u_surface.yzw, u_surfaceColor.w, slope, crust) * u_surfaceColor.rgb;
    vec3 N = normalize(vec3(-slope.x, 1.0, -slope.y));
    vec3 rock = vec3(0.030, 0.022, 0.020);
    float firstShadow = 2.0;
    vec3 up = vec3(0.0, 1.0, 0.0);
    vec3 lit = rock * lightAround(N) * u_lightCount.y;
    if (u_lightCount.x > 0.5)
        lit += shadeLight(u_lightPos[0], u_lightDirs[0], u_lightColors[0], u_lightSpot[0], at, up, N, V, rock, vec3_splat(0.04), vec3_splat(1.0), 0.30, firstShadow);
    return color + lit * (0.25 + 0.75 * crust);
}
#endif

void main()
{
#if TOMS_RICH
    if ((u_surface.x > 1.5 && u_surface.x < 2.5) || u_surface.x > 4.5)
    {
        vec3 toEye = normalize(u_camPos.xyz - v_worldPos);
        vec3 w;
        if (u_surface.x > 4.5) w = lavaAt(v_worldPos, toEye, v_color0);
        else w = waterAt(v_worldPos, toEye, v_color0, gl_FragCoord.xy);
        if (u_haze.x > 0.0)
        {
            vec4 haze = hazeTo(u_camPos.xyz, v_worldPos);
            w = mix(w, haze.rgb, haze.a);
        }
        w *= u_camPos.w;
        vec2 inFog = u_fog.w > 0.0 ? fogAt(v_worldPos) : vec2(1.0, 1.0);
        if (u_groundColor.w < -0.5) w = acesCurve(w);   // (the fog's colours are the screen's: there and back)
        else if (u_groundColor.w > 0.5) w = aces(w);
        vec3 c = fogged(max(w, vec3_splat(0.0)), 1.0, inFog).rgb;
        if (u_groundColor.w < -0.5) c = packHdr(acesBack(c));
        gl_FragColor = vec4(u_skyColor.w > 0.5 ? pow(abs(c), vec3_splat(1.0 / 2.2)) : c, u_groundColor.w < -1.5 ? farIn(length(v_worldPos - u_camPos.xyz)) : 1.0);
        return;
    }
#endif
    // Base colour.
    vec4 base = u_baseColor * v_color0;
    float paved = 0.0;
    bool ground = u_uvRotation.w < -0.5 && u_uvRotation.w > -1.5;
    bool grass = u_uvRotation.w < -1.5;   // its normals point up from both sides, like the ground's under it
    if (ground)
    {
        vec4 g = groundAt(v_texcoord0.xy, v_color0, v_worldPos);
        base = vec4(u_baseColor.rgb * g.rgb, 1.0);
        paved = g.w;
    }
    else if (u_texSet.x > 0.5)
    {
        vec4 t = texture2D(s_baseColor, uvFor(v_texcoord0, u_texSet.x));   // an sRGB texture: sampled linear
        if (u_uvRotation.y > 0.5) t.rgb = toLinear(t.rgb);                 // (a 2D sprite's on the web, Android: color_space.h)
        base *= t;
    }
#if !TOMS_LITE
    if (u_emissiveCutoff.w >= 0.0 && base.a < u_emissiveCutoff.w) discard;

    // Deep in the fog (never seen, out of sight): the fog's colour, or nothing for a sprite -- no light worked out
    // See-through (docs/gameplay/29): a model's pixel between the eye and the hero, inside the cone to him, above the ground, is
    // left out of the model's own draw and drawn again in the see-through pass, blended at u_fogKind.w (a wall half there)
    if (u_seeThrough.w > 0.0 && u_fogKind.x < 0.5)
    {
        bool inCone = false;
        if (v_worldPos.y > 0.05)
        {
            vec3 seg = u_seeThrough.xyz - u_camPos.xyz;
            float t = dot(v_worldPos - u_camPos.xyz, seg) / max(dot(seg, seg), 1e-4);
            // a cone from the eye to him (his outline as the eye sees it): thin near the eye, w metres round him
            inCone = t > 0.0 && t < 1.0 && length(v_worldPos - (u_camPos.xyz + seg * t)) < u_seeThrough.w * t;
        }
        if (inCone != (u_fogKind.z > 0.5)) discard;
    }
#endif

    bool bright = u_groundColor.w < -0.5;   // tone mapped later, with the whole picture (fs_finish.sc)
    bool withFar = u_groundColor.w < -1.5;  // (not blended: its alpha is free to say how far it is)
    float farAlpha = farIn(length(v_worldPos - u_camPos.xyz));
    vec2 fog = vec2(1.0, 1.0);
    if (u_fog.w > 0.0)
    {
        fog = fogAt(v_worldPos);
        if (fog.y <= 0.0 || (u_fogKind.x > 1.5 && fog.x <= 0.0))
        {
#if !TOMS_LITE
            if (u_fogKind.x > 0.5) discard;
#endif
            vec3 fc = bright ? packHdr(acesBack(u_fogColor.rgb)) : u_fogColor.rgb;
            gl_FragColor = vec4(u_skyColor.w > 0.5 ? pow(abs(fc), vec3_splat(1.0 / 2.2)) : fc, withFar ? farAlpha : base.a);
            return;
        }
    }

#if !TOMS_LITE
    if (u_texSet2.y > 0.5)   // KHR_materials_unlit
    {
        vec4 uc = fogged(base.rgb, base.a, fog);
        if (bright) uc.rgb = packHdr(acesBack(uc.rgb));
        gl_FragColor = vec4(u_skyColor.w > 0.5 ? pow(abs(uc.rgb), vec3_splat(1.0 / 2.2)) : uc.rgb, withFar ? farAlpha : uc.a);
        return;
    }
#endif

    float metallic = u_pbr.x;
    float rough = u_pbr.y;
    if (u_texSet.y > 0.5)
    {
        vec4 mr = texture2D(s_metalRough, uvFor(v_texcoord0, u_texSet.y));
        rough *= mr.g;
        metallic *= mr.b;
    }
#if TOMS_RICH
    bool hot = u_surface.x > 3.5 && u_surface.x < 4.5;
    float hotNear = 0.0, hotShade = 1.0;
    if (hot)   // the cracks of a cooled ground, or a crystal's inside (its vertex colour)
    {
        vec3 pic = texture2D(s_metalRough, uvFor(v_texcoord0, u_texSet.y)).rgb;
        hotNear = pic.b;
        hotShade = pic.r;
        metallic = 0.0;
        if (u_surface.w > 0.5) base.rgb *= v_color0.r / max(v_color0.rgb, vec3_splat(0.02));
    }
    // Wet ground: its picture's blue is how high each place is, and water stands in the low ones
    bool wet = u_surface.x > 0.5 && u_surface.x < 1.5;
    float pool = 0.0;
    if (wet)
    {
        float high = metallic / max(u_pbr.x, 0.01);
        metallic = 0.0;
        float under = u_surface.y - (v_worldPos.y + (high - 0.5) * u_surface.z);   // the water over it, metres
        pool = smoothstep(-0.003, 0.004, under);
        float damp = max(u_surface.w, smoothstep(-0.05, 0.0, under));
        base.rgb *= mix(1.0, 0.42, damp);
        rough = mix(rough, max(rough * 0.78, 0.34), damp);
        base.rgb *= mix(vec3_splat(1.0), exp(-vec3(9.0, 14.0, 22.0) * max(under, 0.0)), pool);
        rough = mix(rough, 0.03, pool);
    }
#endif
    if (ground) rough = mix(rough, 0.80, paved);   // worn stone shines a little; grass and earth do not
    rough = clamp(rough, 0.04, 1.0);
    float a = rough * rough;

    // Normal. A double-sided material's back face is lit from its own side: decided from the normal
    // and the view, not gl_FrontFacing -- Direct3D calls clockwise triangles "front" while glTF's
    // front faces are counter-clockwise, so that flag is backwards there.
    vec3 V = normalize(u_camPos.xyz - v_worldPos);
    vec3 N = normalize(v_normal);
    if (u_matParams.x > 0.5 && !grass && dot(N, V) < 0.0) N = -N;
    if (u_texSet.z > 0.5)
    {
        vec2 uv = uvFor(v_texcoord0, u_texSet.z) * (ground ? 1.6 : 1.0);   // (as groundAt)
        vec3 T;
        vec3 B;
        if (u_texSet2.z > 0.5)
        {
            T = normalize(v_tangent.xyz - N * dot(N, v_tangent.xyz));
            B = cross(N, T) * v_tangent.w;
        }
        else   // no tangents in the file: a frame from the derivatives of position and uv
        {
            vec3 dp1 = dFdx(v_worldPos);
            vec3 dp2 = dFdy(v_worldPos);
            vec2 duv1 = dFdx(uv);
            vec2 duv2 = dFdy(uv);
            vec3 dp2perp = cross(dp2, N);
            vec3 dp1perp = cross(N, dp1);
            T = dp2perp * duv1.x + dp1perp * duv2.x;
            B = dp2perp * duv1.y + dp1perp * duv2.y;
            float inv = inversesqrt(max(dot(T, T), dot(B, B)) + 1e-12);
            T *= inv;
            B *= inv;
        }
        vec3 tn = texture2D(s_normalMap, uv).xyz * 2.0 - 1.0;
        tn.xy *= ground ? u_pbr.z * paved : u_pbr.z;
        N = normalize(T * tn.x + B * tn.y + N * tn.z);
    }
#if TOMS_RICH
    if (wet && pool > 0.0)   // the water's own face: level, hardly moving
    {
        float seconds = u_surfaceColor.w;
        vec2 p = v_worldPos.xz * 9.0;
        vec2 slope = vec2(sin(p.x + seconds * 1.3 + sin(p.y * 1.7)), sin(p.y * 1.2 - seconds * 1.1 + sin(p.x * 1.4))) * 0.006;
        N = normalize(mix(N, normalize(vec3(slope.x, 1.0, slope.y)), pool));
    }
#endif

    float transmission = u_matParams.y;
    vec3 diffuse = base.rgb * (1.0 - metallic) * (1.0 - transmission);   // glass: light goes through
    // KHR_materials_specular: a dielectric reflects min(F0 colour x texture rgb, 1) x specular at normal incidence and
    // specular at grazing angles (without the extension: 0.04 and 1); metal reflects its base colour, then white.
    float specular = u_specular.w;
#if !TOMS_LITE
    if (u_matParams.z > 0.5) specular *= texture2D(s_specular, uvFor(v_texcoord0, u_matParams.z)).a;
#endif
    vec3 specColor = u_specular.rgb;
#if !TOMS_LITE
    if (u_matParams.w > 0.5) specColor *= texture2D(s_specularColor, uvFor(v_texcoord0, u_matParams.w)).rgb;   // sRGB: linear
#endif
    vec3 f0 = mix(min(specColor, vec3_splat(1.0)) * specular, base.rgb, metallic);
    vec3 f90 = vec3_splat(mix(specular, 1.0, metallic));

    // The lights (up to 4; unrolled, see shadeLight()).
    vec3 color = vec3_splat(0.0);
    float firstShadow = 2.0;   // the first shadowed light's term (debug view 5)
    vec3 Ng = normalize(v_normal);   // the surface (not the normal map) for the shadow offset
    if (u_lightCount.x > 0.5)
        color += shadeLight(u_lightPos[0], u_lightDirs[0], u_lightColors[0], u_lightSpot[0], v_worldPos, Ng, N, V, diffuse, f0, f90, a, firstShadow);
#if TOMS_LITE
    if (u_lightCount.x > 1.5) color += lampLight(u_lightPos[1], u_lightDirs[1], u_lightColors[1], u_lightSpot[1], v_worldPos, N, diffuse);
    if (u_lightCount.x > 2.5) color += lampLight(u_lightPos[2], u_lightDirs[2], u_lightColors[2], u_lightSpot[2], v_worldPos, N, diffuse);
    if (u_lightCount.x > 3.5) color += lampLight(u_lightPos[3], u_lightDirs[3], u_lightColors[3], u_lightSpot[3], v_worldPos, N, diffuse);
#else
    if (u_lightCount.x > 1.5)
        color += shadeLight(u_lightPos[1], u_lightDirs[1], u_lightColors[1], u_lightSpot[1], v_worldPos, Ng, N, V, diffuse, f0, f90, a, firstShadow);
    if (u_lightCount.x > 2.5)
        color += shadeLight(u_lightPos[2], u_lightDirs[2], u_lightColors[2], u_lightSpot[2], v_worldPos, Ng, N, V, diffuse, f0, f90, a, firstShadow);
    if (u_lightCount.x > 3.5)
        color += shadeLight(u_lightPos[3], u_lightDirs[3], u_lightColors[3], u_lightSpot[3], v_worldPos, Ng, N, V, diffuse, f0, f90, a, firstShadow);
#endif

    if (grass)   // the sun behind a blade shines through it
    {
        float through = clamp(dot(V, u_lightDirs[0].xyz) * 0.75 + 0.25, 0.0, 1.0);
        color += base.rgb * vec3(0.9, 1.0, 0.5) * u_lightColors[0].rgb * (min(firstShadow, 1.0) * 0.11 * through * through);
    }

    // Ambient: hemisphere irradiance + a reflection of the same hemisphere; or the environment picture's.
    float NoV = clamp(abs(dot(N, V)), 1e-4, 1.0);
    vec3 R = reflect(-V, N);
    vec3 irradiance;
    vec3 reflected;
    if (u_envParams.x > 0.5)
    {
        vec3 n = envDir(N);
        irradiance = u_envSH[0].rgb * 0.282095
                   + (u_envSH[1].rgb * n.y + u_envSH[2].rgb * n.z + u_envSH[3].rgb * n.x) * 0.488603
                   + (u_envSH[4].rgb * (n.x * n.y) + u_envSH[5].rgb * (n.y * n.z) + u_envSH[7].rgb * (n.x * n.z)) * 1.092548
                   + u_envSH[6].rgb * (0.315392 * (3.0 * n.z * n.z - 1.0)) + u_envSH[8].rgb * (0.546274 * (n.x * n.x - n.y * n.y));
        irradiance = max(irradiance, vec3_splat(0.0)) * u_envParams.w;
#if TOMS_LITE   // (so rough that its reflection is the light all round: no picture read)
        reflected = irradiance;
        if (rough < 0.7) reflected = mix(envSample(R, rough * u_envParams.y), irradiance, smoothstep(0.55, 0.7, rough));
#else
        reflected = envSample(R, rough * u_envParams.y);
#endif
    }
    else
    {
        irradiance = hemisphere(N);
        reflected = environment(R, rough);
    }
#if !TOMS_LITE
    // A figure's window: metal is as bright as what it reflects, and a dark place has nothing to show. A studio's lamps instead:
    // a wide one above the camera and a low strip, sharp in polished parts, wide and faint in rough ones.
    if (u_uvRotation.w > 0.0)
    {
        float wide = 0.04 + rough * 0.30;
        float above = smoothstep(0.86 - wide, 0.86 + wide, dot(R, normalize(V + vec3(0.0, 1.05, 0.0))));
        float strip = smoothstep(0.22 + wide, 0.0, abs(R.y + 0.12)) * smoothstep(-0.2, 0.7, dot(R, V)) * 0.22;
        reflected += u_rim.rgb * (u_uvRotation.w * ((above + strip) * (1.0 - 0.6 * rough) + 0.20 * smoothstep(-0.7, 0.9, R.y)));
    }
#endif
#if TOMS_RICH
    if (wet)   // (the light is x the ambient below: the picture's own is whole already)
        reflected = mix(reflected, reflectionAt(v_worldPos, R, rough, gl_FragCoord.xy) / max(u_lightCount.y, 0.01), smoothstep(0.55, 0.3, rough));
    vec3 coat = vec3_splat(0.0);
    if (u_surface.x > 2.5 && u_surface.x < 3.5)
    {
        // Light goes into skin and comes out redder a little way off: past the edge of the shadow, and through thin parts from behind
        vec3 toSun = -u_lightDirs[0].xyz;
        float open = min(firstShadow, 1.0), onto = dot(N, toSun);
        float round = clamp((onto + 0.45) / 1.45, 0.0, 1.0);
        vec3 under = vec3(1.0, 0.42, 0.24) * sqrt(max(base.rgb, vec3_splat(0.0)));
        vec3 deepLight = under * (u_lightColors[0].rgb / PI) * (max(round * round - max(onto, 0.0), 0.0) * (0.35 + 0.65 * open)
                       + 0.55 * open * pow(clamp(dot(V, -normalize(toSun + Ng * 0.35)), 0.0, 1.0), 4.0) * (1.0 - clamp(dot(Ng, V), 0.0, 1.0)));
        color += deepLight * u_surface.y * (1.0 - metallic);
        // The wet coat over it, smoother than the skin
        vec3 Nc = normalize(mix(N, Ng, 0.35));
        float facing = clamp(abs(dot(Nc, V)), 1e-4, 1.0);
        float F = 0.03 + 0.97 * pow(1.0 - facing, 5.0);
        vec3 Rc = reflect(-V, Nc);
        coat = (u_envParams.x > 0.5 ? envSample(Rc, 0.22 * u_envParams.y) : environment(Rc, 0.22)) * (F * 0.8);
        vec3 none = vec3_splat(0.0);
        color += directLight(toSun, u_lightColors[0].rgb * open, Nc, V, none, vec3_splat(0.03), vec3_splat(1.0), 0.045) * u_surface.z;
        for (int k = 1; k < 4; k++)
            if (float(k) < u_lightCount.x && u_lightPos[k].w > 0.5)
            {
                vec3 to = u_lightPos[k].xyz - v_worldPos;
                float d2 = max(dot(to, to), 0.01);
                color += directLight(to * inversesqrt(d2), u_lightColors[k].rgb / d2, Nc, V, none, vec3_splat(0.03), vec3_splat(1.0), 0.045) * u_surface.z;
            }
    }
#endif
    vec3 ambient = diffuse * irradiance + envBRDF(f0, f90, rough, NoV) * reflected;
#if TOMS_RICH
    if (u_surface.x > 2.5 && u_surface.x < 3.5) ambient += coat * u_surface.z;
#endif
    float ao = 1.0;
    if (u_texSet.w > 0.5) ao = mix(1.0, texture2D(s_occlusion, uvFor(v_texcoord0, u_texSet.w)).r, u_pbr.w);
#if TOMS_RICH
    if (hot) ao *= hotShade;
#endif
    color += ambient * u_lightCount.y * ao;
#if !TOMS_LITE
    color += diffuse * heatLight(v_worldPos, N) * (0.35 + 0.65 * ao);
#endif

    vec3 emissive = u_emissiveCutoff.rgb;
    if (u_texSet2.x > 0.5)
    {
        vec3 et = texture2D(s_emissive, uvFor(v_texcoord0, u_texSet2.x)).rgb;
        emissive *= u_uvRotation.y > 0.5 ? toLinear(et) : et;
    }
#if TOMS_RICH
    if (hot)
    {
        float seconds = u_surfaceColor.w;
        float under = fireUnder(v_worldPos.xz, seconds);
        if (u_surface.w > 0.5)   // a crystal: the fire in its middle, seen through the faces turned to the eye
        {
            float inside = (v_color0.g - 0.05) / 0.95 * (0.72 + 0.28 * sin(seconds * 0.9 + v_worldPos.x * 1.7 + v_worldPos.z * 2.3)) * (0.55 + 0.45 * NoV) * (0.75 + 0.5 * hotShade);
            emissive += hotColor(clamp(inside * 1.15, 0.0, 0.92)) * u_surface.y * smoothstep(0.02, 0.15, inside);
        }
        else
        {
            float open = smoothstep(1.0 - u_surface.z - 0.22, 1.0 - u_surface.z + 0.22, under);
            float there = hotNear * mix(0.45, 1.0, open);
            float core = smoothstep(0.62, 0.97, there);
            float hotter = 0.5 + 0.5 * sin(v_worldPos.x * 3.1 + 2.0 * sin(v_worldPos.z * 2.3) + seconds * 0.3) * sin(v_worldPos.z * 3.7 + v_worldPos.x - seconds * 0.23);
            emissive += hotColor(core * (0.34 + 0.20 * open + 0.26 * hotter * open)) * (core * u_surface.y);
            emissive += base.rgb * vec3(3.2, 0.42, 0.03) * (there * there * there * open * u_surface.y * 2.2);   // on the plates' edges
        }
        emissive *= u_surfaceColor.rgb;
    }
#endif
#if !TOMS_LITE
    // a sprite's glow (its own picture) takes its colour too, so a tinted sprite stays tinted (enemies.json "tint")
    if (u_fogKind.x > 0.5) emissive *= v_color0.rgb;
#endif
    color += emissive;
#if !TOMS_LITE
    // A figure's own light, flat in its painted colours, beside the parts that glow by themselves (on the metal of a shining one
    // it would look like paint: less there)
    color += base.rgb * u_rim.w * (u_uvRotation.w > 0.0 ? mix(0.8, 0.22, metallic) : 1.0);
    // The light along a figure's outline, by the surface's own direction (not the normal map's: one clean line), more from above
    if (u_rim.x + u_rim.y + u_rim.z > 0.0)
    {
        float edge = 1.0 - clamp(abs(dot(Ng, V)), 0.0, 1.0);
        float side = dot(Ng, V) < 0.0 ? -Ng.y : Ng.y;
        edge = smoothstep(0.3, 1.0, edge);
        color += u_rim.rgb * (0.12 + 0.88 * base.rgb) * edge * edge * clamp(side * 0.75 + 0.4, 0.0, 1.0);
    }

    // Debug views.
    if (u_texSet2.w > 0.5 && u_texSet2.w < 1.5) color = toLinear(N * 0.5 + 0.5);
    else if (u_texSet2.w > 1.5 && u_texSet2.w < 2.5) color = base.rgb;
    else if (u_texSet2.w > 2.5 && u_texSet2.w < 3.5) color = toLinear(vec3(0.0, rough, metallic));
    else if (u_texSet2.w > 3.5 && u_texSet2.w < 4.5) color = toLinear(vec3(fract(v_texcoord0.xy), 0.0));
    else if (u_texSet2.w > 4.5) color = firstShadow > 1.5 ? vec3(0.0, 0.0, 0.4) : vec3_splat(firstShadow);   // blue: no shadow map
    else
#endif
    {
        if (u_haze.x > 0.0)
        {
            vec4 haze = hazeTo(u_camPos.xyz, v_worldPos);
            color = mix(color, haze.rgb, haze.a);
        }
        color *= u_camPos.w;   // exposure
        if (u_groundColor.w > 0.5) color = aces(color);
    }
    vec4 withFog = fogged(max(color, vec3_splat(0.0)), base.a, fog);
    color = withFog.rgb;
    if (u_skyColor.w > 0.5) color = pow(max(color, vec3_splat(0.0)), vec3_splat(1.0 / 2.2));
    float alpha = withFog.a;
#if !TOMS_LITE
    if (u_fogKind.z > 0.5) alpha *= u_fogKind.w;   // the see-through pass: the wall half there
    if (transmission > 0.0)   // premultiplied glass: its reflections, a little of its tint, more cover at grazing angles
    {
        float cover = mix(base.a, clamp(0.12 + pow(1.0 - NoV, 3.0) * 0.8, 0.0, 1.0), transmission);
        color += base.rgb * 0.08 * transmission;
        alpha = cover;
    }
#endif
    if (bright) color = packHdr(max(color, vec3_splat(0.0)));
    gl_FragColor = vec4(color, withFar ? farAlpha : alpha);
}
