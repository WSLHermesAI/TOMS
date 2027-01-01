// embedded_shaders.h -- shader programs compiled by bgfx shaderc at build time and embedded in
// the executable, so F5 works with no shader files next to the exe. The right binary (DXBC,
// SPIR-V, GLSL or ESSL) is picked from bgfx::getRendererType() at runtime.
#pragma once
#include <bgfx/bgfx.h>

namespace toms::next {

// The sprite batch's GPU paths: SpriteInstanced (vs_sprite_inst.sc + fs_sprite.sc, one instance per
// quad); SpriteCompute (cs_sprite.sc, a compute program) + SpriteFromCompute (vs_sprite_cs.sc +
// fs_sprite.sc) for the compute path -- those two are invalid where the backend has no compute shaders.
// FxSpawn / FxUpdate (cs_fx_*.sc): GPU-simulated particles (IRenderer::drawGpuParticles), also compute only.
// Mesh / MeshInstanced (vs_mesh*.sc + fs_mesh.sc): glTF models (gltf_renderer.h); Line (vs_line.sc +
// fs_line.sc): debug lines; MeshShadow / MeshShadowInstanced (vs_mesh*.sc + fs_shadow.sc): the shadow
// pass, depth only. Every backend has them.
enum class eShaderProgram { Sprite, ImGui, RmlUi, SpriteInstanced, SpriteCompute, SpriteFromCompute, FxSpawn, FxUpdate,
                           Mesh, MeshInstanced, Line, MeshShadow, MeshShadowInstanced,
                           MeshAnimTex, MeshShadowAnimTex,   // crowds: vs_mesh_animtex.sc + fs_mesh.sc / fs_shadow.sc
                           MeshLite, MeshLiteInstanced,      // vs_mesh*.sc + fs_mesh_lite.sc: a phone's solid scenery
                           MeshRich, MeshRichInstanced,      // vs_mesh*.sc + fs_mesh_rich.sc: wet ground, water, skin (docs/engine/34)
                           Sky,     // vs_sky.sc + fs_sky.sc: the environment picture behind the models
                           Layer,   // vs_sprite.sc + fs_layer.sc: a layer's picture drawn with its effect (beginLayer)
                           BloomDown, BloomUp, Finish, Shade, ShadeBlur, Keep, Shafts,   // vs_sprite.sc + fs_*.sc: the finishing pass (gltf_renderer/post_pass.h)
                           OceanWater, OceanSky };   // the sea and its sky (ocean_renderer.h)

// Creates the program for the active renderer. Returns an invalid handle (and logs) if the
// renderer type has no embedded binary (e.g. Metal on Windows builds).
bgfx::ProgramHandle f_CreateEmbeddedProgram(eShaderProgram l_eWhich);

}  // namespace toms::next
