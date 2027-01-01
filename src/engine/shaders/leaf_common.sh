// leaf_common.sh -- the shade of leaves nobody sees (docs/engine/34_REALISTIC_ART.md R6): how much of the sun comes through them to a
// place. Used by what is lit (fs_mesh.sh) and by the air between (fs_shafts.sc), so the beams end in the spots of light.
SAMPLER2D(s_leaf, 12);
uniform vec4 u_leaf;         // how much of the sun they take (0: no leaves), 1 / the picture's size (metres), how far they sway (metres), the seconds

float leafAt(vec3 p, vec3 toSun)
{
    if (u_leaf.x <= 0.0) return 1.0;
    vec2 at = p.xz - toSun.xz * (p.y / max(toSun.y, 0.25));   // where the sun's line through it meets the ground
    vec2 sway = vec2(sin(u_leaf.w * 0.7), cos(u_leaf.w * 0.53)) * u_leaf.z;
    float near = texture2DLod(s_leaf, (at + sway) * u_leaf.y, 1.0).r;
    float far = texture2DLod(s_leaf, (vec2(at.y, -at.x) * 0.62 - sway * 0.6) * u_leaf.y + vec2(0.37, 0.61), 2.0).r;
    return mix(1.0, clamp(near * far * 1.35, 0.0, 1.0), u_leaf.x);
}
