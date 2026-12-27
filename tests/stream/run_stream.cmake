# run_stream.cmake -- one stream test (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §6.2; tests/CMakeLists.txt).
#
#   cmake -DGAME=<toms_game> -DPYTHON=<python> -DROOT=<repo> -DNAME=<test> -DSCENARIO=<folder> -DFRAMES=<n>
#         -DSPEED=<MB/s> -DWORK=<scratch dir> [-DCHECK=0] [-DTEXTUREC=<exe>] [-DSETTINGS=<settings.json>] -P run_stream.cmake
# GAME_ARGS: more toms_game options (a list). FRAMES "scenario": the scenario's own frames. TEXTUREC: the pages' ASTC copies too. SETTINGS: the save folder's
# settings.json to start with (a saved download quality).
#
# The web's downloads on Windows: tools/web/file_plan.py lays out a server folder (the PNG pages, as the desktop reads
# them), then the game plays the scenario from the core only, "downloading" the rest from that folder (--stream-test).
# It fails when a file was read before the file list asked for it (exit 4) or, with CHECK (the default), when the
# scenario's scene is not showing at the end (exit 3). The last frame is kept as <WORK>/<NAME>.png.
set(_server "${WORK}/../server")
set(_astc "")   # the pages' ASTC copies (Settings > Download quality), when texturec was built
if(DEFINED TEXTUREC AND EXISTS "${TEXTUREC}")
    set(_astc --texturec "${TEXTUREC}" --astc-cache "${WORK}/../astc")
endif()
set(_models "${WORK}/../models")   # the 3D models packed, their small copies (tools/web/pack_glb.py; kept between the tests)
if(DEFINED TEXTUREC AND EXISTS "${TEXTUREC}")
    execute_process(COMMAND "${PYTHON}" "${ROOT}/tools/web/pack_glb.py" "${ROOT}/assets/media" "${_models}" --texturec "${TEXTUREC}"
                            --astc-cache "${WORK}/../astc_models"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out TIMEOUT 600)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "stream ${NAME}: tools/web/pack_glb.py failed (${_rc})\n${_out}")
    endif()
    list(APPEND _astc --glb "${_models}")
endif()
execute_process(COMMAND "${PYTHON}" "${ROOT}/tools/web/file_plan.py" --out "${_server}" --quiet ${_astc}
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out TIMEOUT 900)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "stream ${NAME}: tools/web/file_plan.py failed (${_rc})\n${_out}")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/save")
if(DEFINED SETTINGS)   # a settings.json to start with (a saved download quality)
    file(COPY_FILE "${SETTINGS}" "${WORK}/save/settings.json")
endif()
set(ENV{TOMS_SAVE_DIR} "${WORK}/save")
set(ENV{TOMS_LANGUAGE} "en")
set(_test --scenario-test)
if(DEFINED CHECK AND NOT CHECK)
    set(_test "")
endif()
set(_frames "--frames=${FRAMES}")
if(FRAMES STREQUAL "scenario")   # the scenario's own frames and keys, counted from when it starts
    set(_frames "")
endif()
execute_process(COMMAND "${GAME}" "--scenario=${SCENARIO}" ${_test} "--stream-test=${_server}" "--stream-speed=${SPEED}"
                        ${GAME_ARGS} ${_frames} --fixed-dt=16 --design=1024x768 "--screenshot=${WORK}/${NAME}.png"
                WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out TIMEOUT 120)
string(REGEX MATCHALL "\\[(download|stream-test|scenario)\\][^\n]*" _lines "${_out}")
string(JOIN "\n" _report ${_lines})
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "stream ${NAME}: toms_game exited with ${_rc}\n${_report}\n---- full output ----\n${_out}")
endif()
if(_out MATCHES "cannot use this texture format|cannot unpack the texture|\\[res\\] [^\n]*: cannot read")   # a page did not load
    message(FATAL_ERROR "stream ${NAME}: an atlas page could not be made into a texture\n${_report}\n---- full output ----\n${_out}")
endif()
if(_out MATCHES "no 3D stage[^\n]*cannot read")   # a 3D place asked for before its files were here: it is not tried again, the place stays black
    message(FATAL_ERROR "stream ${NAME}: a 3D place was read before its files arrived\n${_report}\n---- full output ----\n${_out}")
endif()
message(STATUS "${_report}\n  screenshot: ${WORK}/${NAME}.png")
