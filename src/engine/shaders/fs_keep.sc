$input v_texcoord0, v_color0, v_solid

// The finished scene kept for the next frame's reflections, smaller, its distances with it (gltf_renderer/rich_pass.h).
#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);

void main() { gl_FragColor = texture2DLod(s_tex, v_texcoord0, 0.0); }
