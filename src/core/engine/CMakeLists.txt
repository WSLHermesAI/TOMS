# core/engine/ -- the common library (docs/project/17_BUILD_SPEED.md): the code under the game that hardly changes any more
# (animation, particles, glTF, pictures, resources, jobs, timers, downloads). Nothing here includes a game header, so a
# change in the game never compiles it again; the tools link the same libraries instead of compiling their own copies.
#
#   toms_anim      node animation (docs/engine/05_ANIMATION.md)
#   toms_fx        particles (docs/engine/07_PARTICLES.md), on toms_anim
#   toms_resource_log  what was loaded and let go, for the performance report
#   toms_engine    all the rest, on both. toms_core (the game's own code, src/game) links it
#   toms_physics   glTF physics on Jolt: only what simulates links it (gltf_viewer, the tests)
#
# A new engine file: a line in its list here. Code that needs the game's data or names belongs to src/core/game.
set(E ${CMAKE_CURRENT_SOURCE_DIR})

# What every library of ours reads at the start of each file, compiled once (docs/project/17_BUILD_SPEED.md). Only headers
# that never change: no header of the project. Desktop MSVC and the web; Android compiles without it, so a file still has to
# include what it uses.
option(TOMS_PCH "Precompiled headers: json, glm and the standard library read once (MSVC, the web)" ON)
function(toms_shared_pch target)
    if((MSVC OR EMSCRIPTEN) AND TOMS_PCH)
        if(target STREQUAL "toms_anim")
            target_precompile_headers(${target} PRIVATE "${TOMS_CORE_SRC}/engine/toms_pch.h")
        else()
            target_precompile_headers(${target} REUSE_FROM toms_anim)
        endif()
    endif()
endfunction()

# ---- toms_anim ----
add_library(toms_anim STATIC
    ${E}/anim_clip.h ${E}/anim_player.h
    ${E}/anim/anim_clip.cpp         # a clip's keys, sampled (anim_clip.h)
    ${E}/anim/anim_evaluate.cpp     # every node's pose at a time
    ${E}/anim/anim_pose_cache.cpp   # the poses of a playing clip
    ${E}/anim/anim_json.cpp         # .anim files
    ${E}/anim/anim_character.cpp    # a clip fitted to another sprite
    ${E}/anim/anim_player.cpp       # cAnimPlayer, cCharacterRig (anim_player.h)
    ${E}/anim/anim_set.cpp          # .animset: a character and its weapons (anim_set.h)
    ${E}/anim/anim_atlas.cpp        # its sprites and meshes
    ${E}/anim/anim_draw_list.cpp    # the batches
    ${E}/anim/anim_skin.cpp         # bones and lattices
    ${E}/anim/anim_effects.cpp      # layers and afterimages
    ${E}/sprite_mesh.h ${E}/sprite_mesh.cpp)   # meshes of skinned sprites (docs/engine/16)
toms_target_defaults(toms_anim)
target_include_directories(toms_anim PUBLIC ${E}   # anim_clip.h, anim_player.h, atlas_file.h, render_iface.h
    ${TOMS_THIRD_PARTY_DIR}                        # <tweeny/easing.h>
    ${TOMS_THIRD_PARTY_DIR}/json)                  # <json.hpp>
target_link_libraries(toms_anim PUBLIC glm::glm)
set_target_properties(toms_anim PROPERTIES FOLDER "toms/common")
toms_shared_pch(toms_anim)

# ---- toms_fx ----
add_library(toms_fx STATIC
    ${E}/particle_fx.h
    ${E}/particle/particle_fx.cpp     # the data and its checks (particle_fx.h)
    ${E}/particle/particle_json.cpp   # .particle files
    ${E}/particle/particle_play.cpp   # spawning and moving
    ${E}/particle/particle_draw.cpp)
toms_target_defaults(toms_fx)
target_link_libraries(toms_fx PUBLIC toms_anim)   # Ease, AtlasRef, AtlasSet; include dirs
set_target_properties(toms_fx PROPERTIES FOLDER "toms/common")
toms_shared_pch(toms_fx)

# ---- toms_resource_log ----
# What was loaded and let go (docs/engine/35): of its own, because toms_bgfx notes its pictures in it too, and the editors
# that draw with toms_bgfx link nothing else of this folder.
add_library(toms_resource_log STATIC ${E}/resource_log.h ${E}/resource_log.cpp)
toms_target_defaults(toms_resource_log)
target_include_directories(toms_resource_log PUBLIC ${E})
set_target_properties(toms_resource_log PROPERTIES FOLDER "toms/common")

# ---- toms_engine ----
add_library(toms_engine STATIC
    ${E}/node.cpp ${E}/job_system.cpp ${E}/condition.cpp ${E}/entity_status.cpp ${E}/encounter.cpp ${E}/power_bar.cpp
    ${E}/safe_timer.cpp ${E}/tween.cpp ${E}/timed_hits.cpp   # docs/gameplay/07_GAMEPLAY_PLAN.md phase 0
    ${E}/memory_keeper.cpp  # when unused things are let go (docs/engine/33)
    ${E}/perf_record.cpp   # a run's performance, written over its whole length (docs/engine/35)
    ${E}/perf_window.cpp    # the performance checker's window (F4), its own object (docs/engine/25)
    ${E}/singletons.cpp     # releaseSingletons() at the end of main (docs/engine/15_LEAK_CHECK.md)
    ${E}/gltf_anim_texture.cpp ${E}/gltf_pick.cpp ${E}/gltf_clip_import.cpp ${E}/ocean_sim.cpp
    ${E}/gltf/gltf_model.cpp ${E}/gltf/mesh_refine.cpp ${E}/gltf/gltf_lod.cpp ${E}/gltf/gltf_pose.cpp   # a glTF model: its data, its pose
    ${E}/gltf/gltf_file.cpp ${E}/gltf/packed_model.cpp ${E}/gltf/gltf_material_read.cpp ${E}/gltf/gltf_mesh_read.cpp   # reading one, a part each
    ${E}/gltf/gltf_scene_read.cpp ${E}/gltf/gltf_physics_read.cpp
    ${E}/image_decode.cpp   # PNG/JPG (stb_image) and WebP (libwebp: the web build's atlas pages)
    ${E}/bitmap_font.cpp    # picture fonts: FontText (docs/engine/09_FONT_TOOL.md)
    ${E}/resource.cpp ${E}/resource_types.cpp ${E}/render_object.cpp   # docs/engine/12_RESOURCE_MANAGER.md
    ${E}/glyph_atlas.cpp    # the web's text textures: each character once (docs/gameplay/01_RMLUI.md, Fonts)
    ${E}/sha256.cpp   # a sign-in with Google (docs/gameplay/59)
    ${E}/md5.cpp ${E}/downloads.cpp)   # the web's files downloaded when needed (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md)
toms_target_defaults(toms_engine)
add_subdirectory(${TOMS_SRC_DIR}/game/pictures ${CMAKE_CURRENT_BINARY_DIR}/pictures)   # decoding pictures, a sky's light: optimised in Debug too
target_sources(toms_engine PRIVATE $<TARGET_OBJECTS:toms_pictures> $<TARGET_OBJECTS:toms_meshopt>)
target_include_directories(toms_engine PUBLIC ${TOMS_THIRD_PARTY_DIR}/stb
                                       PRIVATE ${libwebp_SOURCE_DIR}/src   # <webp/decode.h>
                                               ${cgltf_SOURCE_DIR}         # cgltf (gltf/gltf_read.h): one header
                                               ${bgfx_SOURCE_DIR}/bgfx/3rdparty/meshoptimizer/src)   # gltf/gltf_lod.cpp
target_link_libraries(toms_engine PUBLIC toms_fx toms_imgui toms_resource_log PRIVATE webpdecoder)
if(NOT EMSCRIPTEN)   # the job system's worker threads (the web gets -pthread from the root CMakeLists)
    find_package(Threads REQUIRED)
    target_link_libraries(toms_engine PUBLIC Threads::Threads)
endif()
if(ANDROID)
    target_link_libraries(toms_engine PRIVATE log)   # log.h
endif()
set_target_properties(toms_engine PROPERTIES FOLDER "toms/common")
toms_shared_pch(toms_engine)

# ---- toms_physics: glTF physics (KHR_physics_rigid_bodies) on Jolt Physics, docs/engine/08_GLTF.md §7 ----
# Its own library so only what simulates links Jolt (gltf_viewer, the tests); the game does not, yet.
add_library(toms_physics STATIC ${E}/gltf_physics.h ${E}/gltf/physics_world.h ${E}/gltf/gltf_physics.cpp
            ${E}/gltf/physics_build.cpp ${E}/gltf/physics_shapes.cpp)
toms_target_defaults(toms_physics)
target_link_libraries(toms_physics PUBLIC toms_engine PRIVATE Jolt)
# Jolt is built without RTTI; with clang / GCC (the web) a class derived from one of its classes then needs a typeinfo
# Jolt never made ("undefined symbol: typeinfo for JPH::GroupFilter"). MSVC makes it where it is used.
if(NOT MSVC)
    target_compile_options(toms_physics PRIVATE -fno-rtti)
endif()
set_target_properties(toms_physics PROPERTIES FOLDER "toms/common")
