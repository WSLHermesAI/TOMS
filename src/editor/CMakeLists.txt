# editor/ -- the Qt editors that run the game beside them: ui_editor, battle_editor and cinematic_editor (Qt6 Widgets + the bgfx game
# viewport, src/bgfx_viewport). Only configured when Qt 6 (MSVC 64-bit kit) was found (cmake/TomsPrerequisites.cmake).
# (toms_editor, the old editor with the old stage editor, was removed on 2026-10-31: stage_event_editor, ui_editor and
# battle_editor do its jobs.)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# studio_common: the editors' shared Qt code (the English / 中文 switch, Language.h).
if(NOT TARGET studio_common)
    add_subdirectory("${CMAKE_SOURCE_DIR}/tools/studio_common" "${CMAKE_BINARY_DIR}/tools/studio_common")
endif()
# Qt #defines `emit`, which breaks the core Logger::emit() (src/engine/log.h) in files that see both Qt and the game
# headers. Those files use Q_EMIT: the shared viewport here, each editor's own below.
set_source_files_properties(src/bgfx_viewport.cpp PROPERTIES COMPILE_DEFINITIONS QT_NO_EMIT)

# ui_editor: the game's UI files (.rml / .rcss) beside the running game, every edit shown as it is typed
# (docs/gameplay/01_RMLUI.md "The UI editor"). It runs the game in its viewport (src/bgfx_viewport).
add_executable(ui_editor
    src/uied_main.cpp
    src/uied_window.h src/uied_window.cpp
    # uied_window/: the window's files, inspector, hint
    src/uied_window/cursor_hint.h src/uied_window/cursor_hint.cpp
    src/uied_window/window_build.cpp
    src/uied_window/window_files.cpp
    src/uied_window/window_inspect.cpp
    src/uied_logic.h src/uied_logic.cpp
    src/uied_code_edit.h src/uied_code_edit.cpp
    src/bgfx_viewport.h src/bgfx_viewport.cpp)
toms_target_defaults(ui_editor)
set_source_files_properties(src/uied_main.cpp src/uied_window.cpp
    src/uied_window/cursor_hint.cpp
    src/uied_window/window_build.cpp
    src/uied_window/window_files.cpp
    src/uied_window/window_inspect.cpp
    TARGET_DIRECTORY ui_editor PROPERTIES COMPILE_DEFINITIONS QT_NO_EMIT)
target_include_directories(ui_editor PRIVATE src ${CMAKE_SOURCE_DIR}/src/engine/src)
target_link_libraries(ui_editor PRIVATE Qt6::Widgets toms_game_host studio_common)
set_target_properties(ui_editor PROPERTIES
    FOLDER "toms"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
# battle_editor: tune the battle beside the running game (docs/gameplay/13_BATTLE_EDITOR.md). Its own program (the
# owner 2026-10-25); it shares the game viewport like ui_editor.
add_executable(battle_editor
    src/bed_main.cpp
    src/bed_window.h src/bed_window.cpp
    # bed_window/: each part of the window its own object
    src/bed_window/aspect_box.h
    src/bed_window/battle_bar.h src/bed_window/battle_bar.cpp
    src/bed_window/battle_data.h src/bed_window/battle_data.cpp
    src/bed_window/events_tab.h src/bed_window/events_tab.cpp
    src/bed_window/growth_calculator.h src/bed_window/growth_calculator.cpp
    src/bed_window/monster_list.h src/bed_window/monster_list.cpp
    src/bed_window/monster_tab.h src/bed_window/monster_tab.cpp
    src/bed_window/player_tab.h src/bed_window/player_tab.cpp
    src/bed_window/scenarios_tab.h src/bed_window/scenarios_tab.cpp
    src/bed_window/setups_bar.h src/bed_window/setups_bar.cpp
    src/bed_window/weapon_tab.h src/bed_window/weapon_tab.cpp
    src/bed_logic.h src/bed_logic.cpp
    src/bed_text.h src/bed_text.cpp
    src/bed_symbols.h src/bed_symbols.cpp   # the Symbols tab: the staff's circles as symbols (docs/gameplay/22 §5.1)
    # bed_symbols/: its widgets and its picture
    src/bed_symbols/symbol_build.cpp
    src/bed_symbols/symbol_canvas.h src/bed_symbols/symbol_canvas.cpp
    src/bed_play_tools.h src/bed_play_tools.cpp   # Replay, Tuning (F9), Auto-play (F7) tabs (docs/gameplay/34 §6.6)
    # bed_play_tools/: each tab its own object
    src/bed_play_tools/auto_play_results.cpp
    src/bed_play_tools/auto_play_steps.cpp
    src/bed_play_tools/auto_play_tab.h src/bed_play_tools/auto_play_tab.cpp
    src/bed_play_tools/play_helpers.h
    src/bed_play_tools/replay_bar.h src/bed_play_tools/replay_bar.cpp
    src/bed_play_tools/replay_tab.h src/bed_play_tools/replay_tab.cpp
    src/bed_play_tools/tuning_tab.h src/bed_play_tools/tuning_tab.cpp
    src/bed_auto_parts.h src/bed_auto_parts.cpp   # the Auto-play tab's player a run, and its report of the ticked runs
    src/bed_perf_runs.h src/bed_perf_runs.cpp   # its performance recording (docs/engine/35)
    src/bed_run_logs.h src/bed_run_logs.cpp   # each started run's simple log, live
    src/bed_auto_tab_test.cpp   # --auto-tab-test
    src/bgfx_viewport.h src/bgfx_viewport.cpp)
toms_target_defaults(battle_editor)
set_source_files_properties(src/bed_main.cpp src/bed_window.cpp src/bed_symbols.cpp src/bed_play_tools.cpp
    src/bed_auto_parts.cpp src/bed_perf_runs.cpp src/bed_run_logs.cpp src/bed_auto_tab_test.cpp src/bed_text.cpp
    src/bed_window/battle_bar.cpp
    src/bed_window/battle_data.cpp
    src/bed_window/events_tab.cpp
    src/bed_window/growth_calculator.cpp
    src/bed_window/monster_list.cpp
    src/bed_window/monster_tab.cpp
    src/bed_window/player_tab.cpp
    src/bed_window/scenarios_tab.cpp
    src/bed_window/setups_bar.cpp
    src/bed_window/weapon_tab.cpp
    src/bed_symbols/symbol_build.cpp
    src/bed_symbols/symbol_canvas.cpp
    src/bed_play_tools/auto_play_results.cpp
    src/bed_play_tools/auto_play_steps.cpp
    src/bed_play_tools/auto_play_tab.cpp
    src/bed_play_tools/replay_bar.cpp
    src/bed_play_tools/replay_tab.cpp
    src/bed_play_tools/tuning_tab.cpp
    TARGET_DIRECTORY battle_editor PROPERTIES COMPILE_DEFINITIONS QT_NO_EMIT)
target_include_directories(battle_editor PRIVATE src ${CMAKE_SOURCE_DIR}/src/engine/src ${TOMS_THIRD_PARTY_DIR}/json)
target_link_libraries(battle_editor PRIVATE Qt6::Widgets toms_game_host studio_common)
# Its Auto-play tab starts toms_game.exe beside it (offscreen runs, replays): built with it, so F5 on battle_editor alone
# has the game there too (2026-12-14: a Debug editor without it made empty run folders).
if(TARGET toms_game)
    add_dependencies(battle_editor toms_game)
endif()
set_target_properties(battle_editor PROPERTIES
    FOLDER "toms"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
if(TOMS_BUILD_TESTS)
    # the calculator, the setups, the files written back, the window's lists -- no GPU
    add_test(NAME battle_editor.selftest COMMAND battle_editor -platform offscreen --selftest)
    set_tests_properties(battle_editor.selftest PROPERTIES LABELS "unit;studio" TIMEOUT 60)
    # the Auto-play tab by clicks, with made-up runs (docs/gameplay/34 §6.6) -- no GPU
    add_test(NAME battle_editor.auto_tab COMMAND battle_editor -platform offscreen --muted --auto-tab-test)
    set_tests_properties(battle_editor.auto_tab PROPERTIES LABELS "unit;studio" TIMEOUT 60)
    # with a GPU: three monsters, ▶ Battle, the log, Win now
    add_test(NAME smoke.battle_editor COMMAND battle_editor "--smoke=${CMAKE_BINARY_DIR}/test-run/battle_editor_smoke.png")
    set_tests_properties(smoke.battle_editor PROPERTIES LABELS "smoke" TIMEOUT 120)
endif()

# cinematic_editor: the story's cinematics made beside the running game (docs/gameplay/48_CINEMATIC_STORY.md §6)
set(_cined_cpp src/cined/cined_main.cpp src/cined/scene_doc.cpp src/cined/time_line.cpp src/cined/property_panel.cpp src/cined/scene_fields.cpp
    src/cined/camera_hand.cpp src/cined/cinematic_window.cpp src/cined/cinematic_window_build.cpp src/cined/cined_selftest.cpp)
add_executable(cinematic_editor ${_cined_cpp}
    src/cined/scene_doc.h src/cined/time_line.h src/cined/property_panel.h src/cined/camera_hand.h src/cined/cinematic_window.h src/cined/cined_selftest.h
    src/bed_window/aspect_box.h
    src/bgfx_viewport.h src/bgfx_viewport.cpp)
toms_target_defaults(cinematic_editor)
set_source_files_properties(${_cined_cpp} TARGET_DIRECTORY cinematic_editor PROPERTIES COMPILE_DEFINITIONS QT_NO_EMIT)
target_include_directories(cinematic_editor PRIVATE src src/cined ${CMAKE_SOURCE_DIR}/src/engine/src ${TOMS_THIRD_PARTY_DIR}/json)
target_link_libraries(cinematic_editor PRIVATE Qt6::Widgets toms_game_host studio_common)
set_target_properties(cinematic_editor PROPERTIES
    FOLDER "toms"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
if(TOMS_BUILD_TESTS)
    # the scene file, the time line dragged, the rows typed in, undo -- no GPU
    add_test(NAME cinematic_editor.selftest COMMAND cinematic_editor -platform offscreen --selftest)
    set_tests_properties(cinematic_editor.selftest PROPERTIES LABELS "unit;studio" TIMEOUT 60)
    # with a GPU: the baker's scene in the game view, played, the camera moved and taken
    add_test(NAME smoke.cinematic_editor COMMAND cinematic_editor "--smoke=${CMAKE_BINARY_DIR}/test-run/cinematic_editor_smoke.png")
    set_tests_properties(smoke.cinematic_editor PROPERTIES LABELS "smoke" TIMEOUT 120)
endif()

if(TOMS_BUILD_TESTS)
    # the text logic and file handling, no GPU
    add_test(NAME ui_editor.selftest COMMAND ui_editor -platform offscreen --selftest)
    set_tests_properties(ui_editor.selftest PROPERTIES LABELS "unit;studio" TIMEOUT 60)
    # with a GPU: typed text shows in the game before saving, the file stays, inspecting finds the element
    add_test(NAME smoke.ui_editor COMMAND ui_editor "--smoke=${CMAKE_BINARY_DIR}/test-run/ui_editor_smoke.png")
    set_tests_properties(smoke.ui_editor PROPERTIES LABELS "smoke" TIMEOUT 120)
endif()

# Copy the Qt DLLs and plugins next to the exe, so F5 and double-click both work.
if(WIN32)
    if(TARGET Qt6::windeployqt)
        set(_windeployqt $<TARGET_FILE:Qt6::windeployqt>)
    else()
        find_program(_windeployqt_exe windeployqt HINTS "${Qt6_DIR}/../../../bin")
        set(_windeployqt "${_windeployqt_exe}")
    endif()
    if(_windeployqt)
        # each editor copies them itself, so building only one of them (F5 on ui_editor or battle_editor after
        # Delete Cache) still gives a program that starts
        foreach(_qt_editor ui_editor battle_editor cinematic_editor)
            add_custom_command(TARGET ${_qt_editor} POST_BUILD
                COMMAND "${_windeployqt}" --no-translations --no-compiler-runtime --no-system-d3d-compiler
                        --no-opengl-sw "$<TARGET_FILE:${_qt_editor}>"
                COMMENT "windeployqt: copying Qt runtime next to ${_qt_editor}.exe"
                VERBATIM)
        endforeach()
        # windeployqt copies only the windows platform plugin; the --selftest runs use -platform offscreen.
        if(TARGET Qt6::QOffscreenIntegrationPlugin)
            foreach(_qt_editor ui_editor battle_editor cinematic_editor)
                add_custom_command(TARGET ${_qt_editor} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${_qt_editor}>/platforms"
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>"
                            "$<TARGET_FILE_DIR:${_qt_editor}>/platforms/")
            endforeach()
        endif()
    else()
        message(WARNING "[toms] windeployqt not found: copy the Qt DLLs next to the editors or add <Qt>/bin to PATH")
    endif()
endif()
