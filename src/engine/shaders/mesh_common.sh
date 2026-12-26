// mesh_common.sh -- shared by vs_mesh.sc and vs_mesh_inst.sc: GPU skinning.
//
// u_joints: the skin's joint matrices (world x inverse bind), up to gltf_model.h g_iMaxJoints: 128, or 48 on OpenGL ES. ES 3.0
// guarantees only 256 vertex uniform vectors, and 128 matrices are 512: the program then does not link on a phone or tablet
// and nothing is drawn, with no error on screen (2026-11-04: the glTF title on a Xiaomi Pad).
// u_meshFlags.x > 0.5: the vertex is skinned (a_indices / a_weight); else they are ignored.
#if BGFX_SHADER_LANGUAGE_ESSL
uniform mat4 u_joints[48];
#else
uniform mat4 u_joints[128];
#endif
uniform vec4 u_meshFlags;        // x: skinned; y: how much it moves in the wind (0: not)
uniform vec4 u_wind;             // the way it blows (x, z), how strong, the seconds
uniform vec4 u_push;             // what walks through it: xyz the feet, w the radius (0: nothing)

// Grass in the wind (docs/gameplay/39 section 9.9): slow gusts over the meadow and each tuft's own small shiver, more the
// higher (high: 0 the root .. 1 the tip); beside the hero it leans away from him. root: the tuft's own place.
vec3 swayed(vec3 at, vec3 root, float high)
{
    float bend = high * high * u_meshFlags.y;
    float along = dot(root.xz, u_wind.xy);
    float gust = 0.55 + 0.45 * sin(along * 0.45 - u_wind.w * 1.5 + 0.8 * sin(root.x * 0.21 - root.z * 0.17));
    float shiver = sin(u_wind.w * 5.3 + root.x * 3.7 + root.z * 5.1 + at.x * 4.0) * 0.18;
    vec2 off = u_wind.xy * (u_wind.z * (0.16 * gust + 0.10 * shiver)) + vec2(-u_wind.y, u_wind.x) * (u_wind.z * 0.06 * shiver);
    vec2 from = root.xz - u_push.xz;
    float far = length(from);
    if (far < u_push.w) off += from / max(far, 0.05) * (0.34 * (1.0 - far / u_push.w));
    at.xz += off * bend;
    at.y -= dot(off, off) * bend * 1.2;   // a bent blade is lower
    return at;
}

mat4 skinMatrix(vec4 indices, vec4 weights)
{
    return weights.x * u_joints[int(indices.x)] + weights.y * u_joints[int(indices.y)]
         + weights.z * u_joints[int(indices.z)] + weights.w * u_joints[int(indices.w)];
}

// Object space -> world (the vertex inputs are passed in: HLSL has them only as main()'s parameters): skinning (when on), then the model matrix.
void meshTransform(mat4 model, vec3 position, vec3 normal, vec4 tangent, vec4 indices, vec4 weights,
                   out vec4 worldPos, out vec3 worldNormal, out vec4 worldTangent)
{
    vec4 p = vec4(position, 1.0);
    vec3 n = normal;
    vec3 t = tangent.xyz;
    if (u_meshFlags.x > 0.5)
    {
        mat4 skin = skinMatrix(indices, weights);
        p = mul(skin, p);
        n = mul(skin, vec4(n, 0.0)).xyz;
        t = mul(skin, vec4(t, 0.0)).xyz;
    }
    worldPos = mul(model, p);
    worldNormal = normalize(mul(model, vec4(n, 0.0)).xyz);
    worldTangent = vec4(normalize(mul(model, vec4(t, 0.0)).xyz + vec3(1e-6, 0.0, 0.0)), tangent.w);
}
