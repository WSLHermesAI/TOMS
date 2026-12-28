# actor_editor -- the binding editor of the 3D fighters (docs/engine/29_3D_HERO.md §4): the weapon in the hero's hand, the arrow,
# and each clip's effects, sounds and blow, tried on a target on the battle's own stage. It writes assets/data/actors3d.json and
# plays with the game's own code (toms_core's actors, toms_game_host's battle stage), so what is seen here is what the game shows.
# A Qt window in 中文 and English (tools/studio_common), the picture bgfx's. Windows desktop only.
if(NOT TARGET studio_common)
    add_subdirectory("${CMAKE_SOURCE_DIR}/tools/studio_common" "${CMAKE_BINARY_DIR}/tools/studio_common")
endif()
set(_actor_cpp main.cpp actor_editor.cpp actor_file.cpp test_post.cpp actor_view.cpp actor_line.cpp actor_boxes.cpp
    actor_form.cpp actor_form_build.cpp actor_window.cpp actor_selftest.cpp)
add_executable(actor_editor ${_actor_cpp} actor_editor.h actor_file.h test_post.h actor_view.h actor_line.h actor_boxes.h
               actor_form.h actor_window.h actor_selftest.h)
toms_target_defaults(actor_editor)
target_link_libraries(actor_editor PRIVATE Qt6::Widgets toms_game_host toms_core toms_bgfx studio_common)
set_target_properties(actor_editor PROPERTIES FOLDER "tools" VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
target_compile_definitions(actor_editor PRIVATE QT_NO_EMIT TOMS_DEFAULT_ASSET_DIR="${TOMS_ASSET_DIR}")   # (emit: a function of the game's)

if(WIN32)   # the Qt DLLs and plugins beside the exe: F5 and a double-click both work, also when only this one was built
    if(TARGET Qt6::windeployqt)
        set(_windeployqt $<TARGET_FILE:Qt6::windeployqt>)
    else()
        find_program(_windeployqt_exe windeployqt HINTS "${Qt6_DIR}/../../../bin")
        set(_windeployqt "${_windeployqt_exe}")
    endif()
    if(_windeployqt)
        add_custom_command(TARGET actor_editor POST_BUILD
            COMMAND "${_windeployqt}" --no-translations --no-compiler-runtime --no-system-d3d-compiler --no-opengl-sw "$<TARGET_FILE:actor_editor>"
            COMMENT "windeployqt: copying Qt runtime next to actor_editor.exe" VERBATIM)
    else()
        message(WARNING "[toms] windeployqt not found: copy the Qt DLLs next to actor_editor or add <Qt>/bin to PATH")
    endif()
endif()

if(TOMS_BUILD_TESTS)
    # Every actor opened, every clip played with its weapon, arrow, effects and sounds in a hidden window; the form, the time line and
    # both languages; nothing is saved.
    add_test(NAME tools.actor_editor_selftest COMMAND actor_editor --self-test)
    set_tests_properties(tools.actor_editor_selftest PROPERTIES LABELS "smoke;actors" RUN_SERIAL TRUE TIMEOUT 120
                         WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
