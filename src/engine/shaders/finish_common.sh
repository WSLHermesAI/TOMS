// finish_common.sh -- the bright (HDR) picture and the haze (docs/gameplay/39_TOWN_3D.md §9.3), shared by the shaders that draw into
// that picture (fs_mesh.sc, fs_sky.sc) and those that finish it (fs_bloom_down.sc, fs_finish.sc).

// A bright colour is stored pressed into 0..1, so that the smooth edges' samples, averaged when the picture is read, weigh by what
// is seen: a very bright sample next to a dark one leaves no hard step. Up to 15 x white.
vec3 packHdr(vec3 c)
{
    float m = max(c.r, max(c.g, c.b));
    c *= min(1.0, 15.0 / max(m, 1e-4));
    return c / (1.0 + min(m, 15.0));
}

vec3 unpackHdr(vec3 c)
{
    float m = min(max(c.r, max(c.g, c.b)), 0.9375);   // (blended light may go over)
    return min(c, vec3_splat(0.9375)) / (1.0 - m);
}

vec3 acesCurve(vec3 x)
{
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

// The light that acesCurve() turns into y: what must keep its own colour (an unlit sign) through the finishing pass.
vec3 acesBack(vec3 y)
{
    y = clamp(y, 0.0, 0.93);
    vec3 a = 2.51 - 2.43 * y;
    vec3 b = 0.03 - 0.59 * y;
    return (-b + sqrt(b * b + 0.56 * a * y)) / (2.0 * a);
}

// The bright picture's alpha: how far the thing in it is (metres from the eye), 0 where there is only sky. The near weighs more when
// the smooth edges' samples are averaged.
float farIn(float metres) { return 1.0 / (1.0 + metres); }
float farOf(float a) { return 1.0 / max(a, 1e-4) - 1.0; }
