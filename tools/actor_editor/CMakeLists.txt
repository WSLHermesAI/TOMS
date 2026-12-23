# actor_editor -- the binding editor of the 3D fighters (docs/engine/29_3D_HERO.md §4): the weapon in the hero's hand, the arrow,
# and each clip's effects, sounds and blow, tried on a target on the battle's own stage. It writes assets/data/actors3d.json and
# plays with the game's own code (toms_core's actors, toms_game_host's battle stage), so what is seen here is what the game shows.
# SDL3 window, bgfx, ImGui. Windows desktop only.
add_executable(actor_editor main.cpp actor_editor.h actor_editor.cpp actor_panels.h actor_panels.cpp actor_timeline.cpp
               actor_file.h actor_file.cpp test_post.h test_post.cpp)
toms_target_defaults(actor_editor)
target_link_libraries(actor_editor PRIVATE toms_game_host toms_core toms_bgfx ${TOMS_SDL3_TARGET})
set_target_properties(actor_editor PROPERTIES FOLDER "tools" VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
if(WIN32)
    set_target_properties(actor_editor PROPERTIES WIN32_EXECUTABLE FALSE)   # console: the log goes there
endif()
target_compile_definitions(actor_editor PRIVATE TOMS_DEFAULT_ASSET_DIR="${TOMS_ASSET_DIR}")

if(TOMS_BUILD_TESTS)
    # Every actor opened, every clip played with its weapon, arrow, effects and sounds in a hidden window; nothing is saved.
    add_test(NAME tools.actor_editor_selftest COMMAND actor_editor --self-test)
    set_tests_properties(tools.actor_editor_selftest PROPERTIES LABELS "smoke;actors" RUN_SERIAL TRUE TIMEOUT 120
                         WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
