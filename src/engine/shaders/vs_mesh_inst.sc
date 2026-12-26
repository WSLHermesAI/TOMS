$input a_position, a_normal, a_tangent, a_texcoord0, a_texcoord1, a_color0, a_indices, a_weight, i_data0, i_data1, i_data2, i_data3
$output v_worldPos, v_normal, v_tangent, v_texcoord0, v_color0

// Instanced glTF primitive (EXT_mesh_gpu_instancing): one draw call, the model matrix per instance
// in i_data0..3 (its columns). Skinning as vs_mesh.sc.
#include <bgfx_shader.sh>
#include "mesh_common.sh"

void main()
{
    mat4 model = mtxFromCols(i_data0, i_data1, i_data2, i_data3);
    vec4 world;
    vec3 n;
    vec4 t;
    meshTransform(model, a_position, a_normal, a_tangent, a_indices, a_weight, world, n, t);
    if (u_meshFlags.y > 0.0) world.xyz = swayed(world.xyz, i_data3.xyz, a_texcoord1.x);
    v_worldPos = world.xyz;
    v_normal = n;
    v_tangent = t;
    v_texcoord0 = vec4(a_texcoord0, a_texcoord1);
    v_color0 = a_color0;
    if (u_meshFlags.y > 0.0)   // a meadow's patches: some greener, some drier
    {
        float dry = 0.5 + 0.25 * (sin(i_data3.x * 0.31 + 1.7 * sin(i_data3.z * 0.17)) + sin(i_data3.z * 0.43 + 1.3 * sin(i_data3.x * 0.23)));
        v_color0.rgb *= mix(vec3(0.70, 0.86, 0.80), vec3(1.28, 1.14, 0.88), dry);
    }
    gl_Position = mul(u_viewProj, world);
}
