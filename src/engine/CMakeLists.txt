# engine/ -- toms_bgfx: everything that talks to bgfx. Both the game and the editor link it.

# ---- shaders: .sc -> shaderc -> headers embedded in the library ----
# toms_compile_shaders (cmake/TomsShaders.cmake): bgfx_compile_shaders with -O 3 in every configuration (bgfx: -O 0 in
# Debug, the floor's shader ~35x slower on the GPU there).
include(${PROJECT_SOURCE_DIR}/cmake/TomsShaders.cmake)
set(TOMS_SHADER_OUT ${CMAKE_CURRENT_BINARY_DIR}/shaders)
if(EMSCRIPTEN)
    set(TOMS_SHADER_PROFILES "")                    # the browser draws with WebGPU only: WGSL (toms_wgsl_shaders, below)
elseif(ANDROID)
    # GLES3 for the OpenGL ES path, and SPIR-V for Vulkan: "auto" prefers Vulkan on a device that
    # has it and falls back to GLES. Without spirv here, a Vulkan device would pick Vulkan and then have
    # no shaders to draw with. (No GLES2 "100_es": this bgfx's shaderc no longer has that profile, and
    # embedded_shaders.cpp only uses essl/ = 300_es.)
    set(TOMS_SHADER_PROFILES 300_es spirv)
elseif(WIN32)
    set(TOMS_SHADER_PROFILES s_5_0 spirv 430 300_es)   # D3D11/12, Vulkan, OpenGL, GLES/WebGL2
else()
    # Linux desktop: no D3D, so no s_5_0. shaderc's HLSL support goes through D3D4Linux, which is only
    # present in a Windows shaderc build -- asking for it on Linux fails with
    # 'HLSL compiler support through D3D4Linux is not compiled in'. Vulkan + GL + GLES remain.
    set(TOMS_SHADER_PROFILES spirv 430 300_es)
endif()
toms_compile_shaders(TYPE VERTEX
    SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_sprite.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_imgui.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_rml.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_sprite_inst.sc
    VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_VS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)
toms_compile_shaders(TYPE FRAGMENT
    SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_sprite.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_imgui.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_rml.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_layer.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_bloom_down.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_bloom_up.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_finish.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shade.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shade_blur.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_keep.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shafts.sc
    VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_FS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)

# 3D meshes (glTF models, src/engine/src/gltf_renderer.*, docs/engine/08_GLTF.md) and debug lines: their own
# varyings (varying_mesh.def.sc); mesh_common.sh (GPU skinning) is included from this folder.
toms_compile_shaders(TYPE VERTEX
    SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_mesh.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_mesh_inst.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_mesh_animtex.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_line.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_sky.sc
    VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying_mesh.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_MESH_VS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)
toms_compile_shaders(TYPE FRAGMENT
    SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_mesh.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_mesh_lite.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_mesh_rich.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_line.sc
                 ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shadow.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_sky.sc
    VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying_mesh.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_MESH_FS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)

# bgfx's rule only follows the .sc file itself: the files they include must rebuild them too.
foreach(_out ${TOMS_MESH_VS_FILES} ${TOMS_MESH_FS_FILES})
    add_custom_command(OUTPUT ${_out} APPEND DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/mesh_common.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/env_common.sh
                       ${CMAKE_CURRENT_SOURCE_DIR}/shaders/finish_common.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/haze_common.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_mesh.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/leaf_common.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/mirror_common.sh)
endforeach()
foreach(_out ${TOMS_FS_FILES})   # (the finishing pass's)
    if(_out MATCHES "fs_(bloom_down|finish|shade|shade_blur|shafts)")
        add_custom_command(OUTPUT ${_out} APPEND DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/finish_common.sh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/leaf_common.sh)
    endif()
endforeach()

# The ocean (src/engine/src/ocean_renderer.*, docs/engine/21_OCEAN_VIEWER.md): its own varyings.
set(_ocean ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
toms_compile_shaders(TYPE VERTEX
    SHADERS      ${_ocean}/vs_ocean_water.sc ${_ocean}/vs_ocean_sky.sc
    VARYING_DEF  ${_ocean}/varying_ocean.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_OCEAN_VS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src ${_ocean}
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)
toms_compile_shaders(TYPE FRAGMENT
    SHADERS      ${_ocean}/fs_ocean_water.sc ${_ocean}/fs_ocean_sky.sc
    VARYING_DEF  ${_ocean}/varying_ocean.def.sc
    OUTPUT_DIR   ${TOMS_SHADER_OUT}
    OUT_FILES_VAR TOMS_OCEAN_FS_FILES
    INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src ${_ocean}
    PROFILES     ${TOMS_SHADER_PROFILES}
    AS_HEADERS)
# bgfx's rule only follows the .sc file itself: the shared file must rebuild them too.
foreach(_out ${TOMS_OCEAN_VS_FILES} ${TOMS_OCEAN_FS_FILES})
    add_custom_command(OUTPUT ${_out} APPEND DEPENDS ${_ocean}/ocean_common.sh)
endforeach()

# The sprite batch's compute path (cs_sprite.sc + vs_sprite_cs.sc): only for the profiles that have
# compute shaders -- not ESSL 3.00 (WebGL2 / GLES3), which keeps the instancing path.
set(TOMS_COMPUTE_PROFILES ${TOMS_SHADER_PROFILES})
list(REMOVE_ITEM TOMS_COMPUTE_PROFILES 300_es)
set(TOMS_CS_FILES "")
if(TOMS_COMPUTE_PROFILES)
    toms_compile_shaders(TYPE COMPUTE
        SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/cs_sprite.sc
                     ${CMAKE_CURRENT_SOURCE_DIR}/shaders/cs_fx_spawn.sc ${CMAKE_CURRENT_SOURCE_DIR}/shaders/cs_fx_update.sc
        VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc
        OUTPUT_DIR   ${TOMS_SHADER_OUT}
        OUT_FILES_VAR _cs
        INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src
        PROFILES     ${TOMS_COMPUTE_PROFILES}
        AS_HEADERS)
    toms_compile_shaders(TYPE VERTEX
        SHADERS      ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_sprite_cs.sc
        VARYING_DEF  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc
        OUTPUT_DIR   ${TOMS_SHADER_OUT}
        OUT_FILES_VAR _vscs
        INCLUDE_DIRS ${bgfx_SOURCE_DIR}/bgfx/src
        PROFILES     ${TOMS_COMPUTE_PROFILES}
        AS_HEADERS)
    set(TOMS_CS_FILES ${_cs} ${_vscs})
endif()

# WebGPU (the web, TOMS_WEB_WEBGPU): every program also in WGSL, wgsl/<name>.bin.h, arrays <name>_wgsl. Compiled here,
# not by bgfx_compile_shaders: it would pass the web's platform (asm.js), and shaderc makes WGSL only for linux (as bgfx's
# own scripts/shader.mk does). No compute set: on WebGPU the sprite batch uses instancing.
set(TOMS_WGSL_FILES "")
function(toms_wgsl_shaders TYPE VARYING)
    cmake_parse_arguments(ARG "" "" "SHADERS;INCLUDES;EXTRA_DEPENDS" ${ARGN})
    foreach(_src ${ARG_SHADERS})
        get_filename_component(_name ${_src} NAME)
        get_filename_component(_we ${_src} NAME_WE)
        set(_out ${TOMS_SHADER_OUT}/wgsl/${_name}.bin.h)
        set(_inc "")
        foreach(_i ${bgfx_SOURCE_DIR}/bgfx/src ${ARG_INCLUDES})
            list(APPEND _inc -i ${_i})
        endforeach()
        add_custom_command(OUTPUT ${_out}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${TOMS_SHADER_OUT}/wgsl
            COMMAND bgfx::shaderc -f ${_src} -o ${_out} --type ${TYPE} --platform linux -p wgsl --varyingdef ${VARYING}
                    ${_inc} --bin2c ${_we}_wgsl -O 3 --Werror
            MAIN_DEPENDENCY ${_src}
            DEPENDS ${VARYING} ${ARG_EXTRA_DEPENDS}
            VERBATIM)
        list(APPEND TOMS_WGSL_FILES ${_out})
    endforeach()
    set(TOMS_WGSL_FILES ${TOMS_WGSL_FILES} PARENT_SCOPE)
endfunction()
if(EMSCRIPTEN AND TOMS_WEB_WEBGPU)
    set(_s ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
    toms_wgsl_shaders(vertex ${_s}/varying.def.sc SHADERS ${_s}/vs_sprite.sc ${_s}/vs_imgui.sc ${_s}/vs_rml.sc ${_s}/vs_sprite_inst.sc)
    toms_wgsl_shaders(fragment ${_s}/varying.def.sc SHADERS ${_s}/fs_sprite.sc ${_s}/fs_imgui.sc ${_s}/fs_rml.sc ${_s}/fs_layer.sc)
    toms_wgsl_shaders(fragment ${_s}/varying.def.sc INCLUDES ${_s} EXTRA_DEPENDS ${_s}/finish_common.sh
                      SHADERS ${_s}/fs_bloom_down.sc ${_s}/fs_bloom_up.sc ${_s}/fs_finish.sc ${_s}/fs_shade.sc ${_s}/fs_shade_blur.sc ${_s}/fs_keep.sc ${_s}/fs_shafts.sc)
    toms_wgsl_shaders(vertex ${_s}/varying_mesh.def.sc INCLUDES ${_s} EXTRA_DEPENDS ${_s}/mesh_common.sh ${_s}/env_common.sh ${_s}/finish_common.sh ${_s}/haze_common.sh ${_s}/fs_mesh.sh
                      SHADERS ${_s}/vs_mesh.sc ${_s}/vs_mesh_inst.sc ${_s}/vs_mesh_animtex.sc ${_s}/vs_line.sc ${_s}/vs_sky.sc)
    toms_wgsl_shaders(fragment ${_s}/varying_mesh.def.sc INCLUDES ${_s} EXTRA_DEPENDS ${_s}/mesh_common.sh ${_s}/env_common.sh ${_s}/finish_common.sh ${_s}/haze_common.sh ${_s}/fs_mesh.sh
                      SHADERS ${_s}/fs_mesh.sc ${_s}/fs_mesh_lite.sc ${_s}/fs_mesh_rich.sc ${_s}/fs_line.sc ${_s}/fs_shadow.sc ${_s}/fs_sky.sc)
    toms_wgsl_shaders(vertex ${_s}/varying_ocean.def.sc INCLUDES ${_s} EXTRA_DEPENDS ${_s}/ocean_common.sh
                      SHADERS ${_s}/vs_ocean_water.sc ${_s}/vs_ocean_sky.sc)
    toms_wgsl_shaders(fragment ${_s}/varying_ocean.def.sc INCLUDES ${_s} EXTRA_DEPENDS ${_s}/ocean_common.sh
                      SHADERS ${_s}/fs_ocean_water.sc ${_s}/fs_ocean_sky.sc)
endif()

# ---- Dear ImGui core (same v1.90.9 as the old build; no platform backend, we feed input) ----
add_library(toms_imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp)
target_include_directories(toms_imgui PUBLIC ${imgui_SOURCE_DIR})
set_target_properties(toms_imgui PROPERTIES FOLDER "third_party")

# ---- toms_bgfx ----
add_library(toms_bgfx STATIC
    src/bgfx_renderer.h   src/bgfx_renderer/bgfx_renderer.cpp
    src/bgfx_renderer/sprite_vertex.h src/bgfx_renderer/sprite_vertex.cpp src/bgfx_renderer/renderer_textures.cpp
    src/bgfx_renderer/renderer_sprites.cpp src/bgfx_renderer/renderer_meshes.cpp
    src/bgfx_renderer/renderer_gpu_particles.cpp src/bgfx_renderer/renderer_layers.cpp
    src/bgfx_renderer/world_groups.h src/bgfx_renderer/world_groups.cpp
    src/bgfx_host.h       src/bgfx_host.cpp
    src/video_memory.h    src/video_memory.cpp src/system_memory.h src/system_memory.cpp
    src/imgui_bgfx.h      src/imgui_bgfx.cpp
    src/embedded_shaders.h src/embedded_shaders.cpp
    src/gltf_renderer.h   src/gltf_renderer/gltf_renderer_parts.h src/gltf_renderer/gltf_renderer.cpp
    src/gltf_renderer/gltf_gpu.cpp src/gltf_renderer/gltf_frame.cpp src/gltf_renderer/gltf_draw.cpp
    src/gltf_renderer/post_pass.h src/gltf_renderer/post_pass.cpp
    src/gltf_renderer/rich_pass.h src/gltf_renderer/rich_pass.cpp src/gltf_renderer/leaf_mask.h src/gltf_renderer/leaf_mask.cpp
    src/ocean_renderer.h  src/ocean_renderer.cpp
    ${TOMS_VS_FILES} ${TOMS_FS_FILES} ${TOMS_CS_FILES} ${TOMS_WGSL_FILES} ${TOMS_MESH_VS_FILES} ${TOMS_MESH_FS_FILES} ${TOMS_OCEAN_VS_FILES} ${TOMS_OCEAN_FS_FILES}
    shaders/varying.def.sc shaders/varying_mesh.def.sc shaders/mesh_common.sh
    shaders/vs_mesh.sc shaders/vs_mesh_inst.sc shaders/vs_mesh_animtex.sc shaders/fs_mesh.sc shaders/fs_mesh_lite.sc shaders/fs_mesh_rich.sc shaders/vs_line.sc shaders/fs_line.sc shaders/fs_shadow.sc
    shaders/env_common.sh shaders/vs_sky.sc shaders/fs_sky.sc
    shaders/varying_ocean.def.sc shaders/ocean_common.sh shaders/vs_ocean_water.sc shaders/fs_ocean_water.sc shaders/vs_ocean_sky.sc shaders/fs_ocean_sky.sc
    shaders/cs_sprite.sc shaders/vs_sprite_cs.sc shaders/cs_fx_spawn.sc shaders/cs_fx_update.sc
    shaders/vs_sprite.sc shaders/fs_sprite.sc shaders/vs_sprite_inst.sc shaders/fs_layer.sc
    shaders/fs_bloom_down.sc shaders/fs_bloom_up.sc shaders/fs_finish.sc shaders/fs_shade.sc shaders/fs_shade_blur.sc shaders/fs_keep.sc shaders/fs_shafts.sc shaders/finish_common.sh shaders/haze_common.sh
    shaders/vs_imgui.sc  shaders/fs_imgui.sc
    shaders/vs_rml.sc    shaders/fs_rml.sc)
toms_target_defaults(toms_bgfx)
target_include_directories(toms_bgfx
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${TOMS_CORE_SRC}/engine                # render_iface.h (the IRenderer contract)
    PRIVATE ${TOMS_SHADER_OUT}
            ${TOMS_THIRD_PARTY_DIR}/stb)
target_link_libraries(toms_bgfx PUBLIC toms_imgui toms_resource_log glm::glm PRIVATE bgfx bx)
# bx requires C++20. Only this target sees bgfx headers, so the core game code stays C++17.
set_target_properties(toms_bgfx PROPERTIES FOLDER "toms" CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)

# RmlUi: the game's whole UI (docs/gameplay/01_RMLUI.md). PUBLIC: the host builds its data model with
# RmlUi's API.
# The D3D/HLSL shader set only exists on Windows (s_5_0 needs shaderc's D3D4Linux support), and
# embedded_shaders.cpp includes those generated headers. One define, set from the same condition that
# chooses the profiles, so the C++ and the profile list cannot drift apart.
if(WIN32)
    target_compile_definitions(toms_bgfx PRIVATE TOMS_SHADER_HAS_DXBC=1)
    target_link_libraries(toms_bgfx PRIVATE dxgi)   # video_memory.cpp: the card's memory (part of Windows)
endif()
if(TOMS_WGSL_FILES)   # the WGSL set (WebGPU in the browser) was built (see above)
    target_compile_definitions(toms_bgfx PRIVATE TOMS_SHADER_HAS_WGSL=1)
endif()
if(TOMS_COMPUTE_PROFILES)   # the compute path's shaders were built (see above)
    target_compile_definitions(toms_bgfx PRIVATE TOMS_SHADER_HAS_COMPUTE=1)
endif()
target_sources(toms_bgfx PRIVATE src/rml_ui.h src/rml_ui.cpp)
if(EMSCRIPTEN)   # the browser draws the UI text (no font files on the web)
    target_sources(toms_bgfx PRIVATE src/rml_canvas_font.h src/rml_canvas_font.cpp)
else()   # FreeType draws it, at the screen's real pixels (rml_sharp_font.h wraps RmlUi's own engine: its private headers)
    target_sources(toms_bgfx PRIVATE src/rml_sharp_font.h src/rml_sharp_font.cpp)
    set_source_files_properties(src/rml_sharp_font.cpp PROPERTIES INCLUDE_DIRECTORIES "${rmlui_SOURCE_DIR}/Source/Core")
endif()
target_link_libraries(toms_bgfx PUBLIC RmlUi::RmlUi)
source_group("shaders" FILES shaders/varying.def.sc shaders/vs_sprite.sc shaders/fs_sprite.sc shaders/vs_sprite_inst.sc
                             shaders/cs_sprite.sc shaders/vs_sprite_cs.sc shaders/cs_fx_spawn.sc shaders/cs_fx_update.sc
                             shaders/vs_imgui.sc shaders/fs_imgui.sc shaders/vs_rml.sc shaders/fs_rml.sc
                             shaders/varying_mesh.def.sc shaders/mesh_common.sh shaders/vs_mesh.sc shaders/vs_mesh_inst.sc shaders/vs_mesh_animtex.sc
                             shaders/fs_mesh.sc shaders/fs_mesh_lite.sc shaders/fs_mesh_rich.sc shaders/fs_mesh.sh shaders/vs_line.sc shaders/fs_line.sc)
