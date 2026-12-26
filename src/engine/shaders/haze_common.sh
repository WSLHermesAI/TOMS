// haze_common.sh -- the air (docs/gameplay/39_TOWN_3D.md §9.3): what is far takes the haze's colour, more of it near the ground, and
// warmer towards the sun. fs_mesh.sc (models) and fs_sky.sc (the horizon) use the same, so that the two meet.
uniform vec4 u_haze;         // how thick (0: none), how fast it thins with the height, clear up to (metres), the most (0..1)
uniform vec4 u_hazeColor;    // rgb (linear), the sun's disc in the sky (x its light; 0: none)
uniform vec4 u_hazeSun;      // towards the sun, how much of its light the air takes
uniform vec4 u_hazeSunColor; // rgb (linear)

vec3 hazeLight(vec3 dir)
{
    float s = max(dot(dir, u_hazeSun.xyz), 0.0);
    return u_hazeColor.rgb + u_hazeSunColor.rgb * (u_hazeSun.w * (0.35 * s * s + 0.65 * pow(s, 10.0)));
}

// rgb: the haze's light, a: how much of it lies between the eye and p
vec4 hazeTo(vec3 eye, vec3 p)
{
    vec3 v = p - eye;
    float d = max(length(v), 1e-3);
    float k = max(u_haze.y, 1e-4);
    float dy = v.y * k;
    float low = exp(-max(eye.y, 0.0) * k);
    float thick = abs(dy) > 1e-3 ? low * (1.0 - exp(-clamp(dy, -40.0, 40.0))) / dy : low;   // its mean on the way
    float amount = u_haze.w * (1.0 - exp(-u_haze.x * max(d - u_haze.z, 0.0) * thick));
    return vec4(hazeLight(v / d), clamp(amount, 0.0, 1.0));
}
