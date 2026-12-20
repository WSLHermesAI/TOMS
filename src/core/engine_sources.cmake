# The engine parts that are built twice -- into toms_core (src/game) and on their own for the tools (tools/anim,
# tools/particle): one list each, so a new file is added in one place. Needs TOMS_CORE_SRC.
set(TOMS_ANIM_SOURCES
    "${TOMS_CORE_SRC}/engine/anim/anim_clip.cpp"         # a clip's keys, sampled (anim_clip.h)
    "${TOMS_CORE_SRC}/engine/anim/anim_evaluate.cpp"     # every node's pose at a time
    "${TOMS_CORE_SRC}/engine/anim/anim_pose_cache.cpp"   # the poses of a playing clip
    "${TOMS_CORE_SRC}/engine/anim/anim_json.cpp"         # .anim files
    "${TOMS_CORE_SRC}/engine/anim/anim_character.cpp"    # a clip fitted to another sprite
    "${TOMS_CORE_SRC}/engine/anim/anim_player.cpp"       # cAnimPlayer, cCharacterRig (anim_player.h)
    "${TOMS_CORE_SRC}/engine/anim/anim_set.cpp"          # .animset: a character and its weapons (anim_set.h)
    "${TOMS_CORE_SRC}/engine/anim/anim_atlas.cpp"        # its sprites and meshes
    "${TOMS_CORE_SRC}/engine/anim/anim_draw_list.cpp"    # the batches
    "${TOMS_CORE_SRC}/engine/anim/anim_skin.cpp"         # bones and lattices
    "${TOMS_CORE_SRC}/engine/anim/anim_effects.cpp")     # layers and afterimages
set(TOMS_PARTICLE_SOURCES
    "${TOMS_CORE_SRC}/engine/particle/particle_fx.cpp"     # the data and its checks (particle_fx.h)
    "${TOMS_CORE_SRC}/engine/particle/particle_json.cpp"   # .particle files
    "${TOMS_CORE_SRC}/engine/particle/particle_play.cpp"   # spawning and moving
    "${TOMS_CORE_SRC}/engine/particle/particle_draw.cpp")
