# TomsShaders.cmake -- toms_compile_shaders(): bgfx.cmake's bgfx_compile_shaders() with the shaders always optimised.
#
# bgfx_compile_shaders() (Build/_deps-src/bgfx/cmake/bgfxToolUtils.cmake) compiles every shader with shaderc -O 0 in the
# Debug configuration. The floor's mesh shader (up to 4 lights, 3x3 shadow taps, fog) then costs about 35x more on the
# GPU: the first-person view ran at ~22 fps in the Debug build against ~800 fps uncapped in Release (the owner,
# 2026-12-02; docs/engine/25_PERFORMANCE.md). A shader is rarely debugged, so every configuration gets -O 3 here; the
# rest is bgfx's (the same arguments, the same outputs, its own argument builder _bgfx_shaderc_parse, and --debug kept
# where bgfx keeps it, so a shader can still be read in a graphics debugger). bgfx's file is third-party: not edited.
#
# toms_compile_shaders(
#     TYPE VERTEX|FRAGMENT|COMPUTE
#     SHADERS filenames
#     VARYING_DEF filename
#     OUTPUT_DIR directory
#     OUT_FILES_VAR variable name
#     INCLUDE_DIRS directories
#     DEFINES defines
#     PROFILES profiles            (src/engine/CMakeLists.txt's TOMS_SHADER_PROFILES; none on the web: WGSL only,
#                                   compiled by toms_wgsl_shaders -- nothing is made then)
#     [AS_HEADERS]
#     [NO_SOURCE_GROUP]
# )
function(toms_compile_shaders)
    set(options AS_HEADERS NO_SOURCE_GROUP)
    set(oneValueArgs TYPE VARYING_DEF OUTPUT_DIR OUT_FILES_VAR)
    set(multiValueArgs SHADERS INCLUDE_DIRS DEFINES PROFILES)
    cmake_parse_arguments(ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" "${ARGN}")
    if(NOT ARGS_PROFILES)   # the web (WebGPU only): no bgfx profile, the WGSL set is made elsewhere
        set(${ARGS_OUT_FILES_VAR} "" PARENT_SCOPE)
        return()
    endif()
    # the platform as bgfx_compile_shaders picks it (the same order)
    if(IOS)
        set(PLATFORM IOS)
    elseif(ANDROID)
        set(PLATFORM ANDROID)
    elseif(UNIX AND NOT APPLE)
        set(PLATFORM LINUX)
    elseif(EMSCRIPTEN)
        set(PLATFORM ASM_JS)
    elseif(APPLE)
        set(PLATFORM OSX)
    elseif(WIN32 OR MINGW OR MSYS OR CYGWIN)
        set(PLATFORM WINDOWS)
    else()
        message(FATAL_ERROR "toms_compile_shaders: unsupported platform")
    endif()

    set(ALL_OUTPUTS "")
    foreach(SHADER_FILE ${ARGS_SHADERS})
        if(NOT ARGS_NO_SOURCE_GROUP)
            source_group("Shaders" FILES "${SHADER_FILE}")
        endif()
        get_filename_component(SHADER_FILE_BASENAME ${SHADER_FILE} NAME)
        get_filename_component(SHADER_FILE_NAME_WE ${SHADER_FILE} NAME_WE)
        get_filename_component(SHADER_FILE_ABSOLUTE ${SHADER_FILE} ABSOLUTE)
        set(OUTPUTS "")
        set(COMMANDS "")
        set(MKDIR_COMMANDS "")
        foreach(PROFILE ${ARGS_PROFILES})
            _bgfx_get_profile_path_ext(${PROFILE} PROFILE_PATH_EXT)
            _bgfx_get_profile_ext(${PROFILE} PROFILE_EXT)
            set(HEADER_PREFIX "")
            if(ARGS_AS_HEADERS)
                set(HEADER_PREFIX .h)
            endif()
            set(OUTPUT ${ARGS_OUTPUT_DIR}/${PROFILE_PATH_EXT}/${SHADER_FILE_BASENAME}.bin${HEADER_PREFIX})
            set(PLATFORM_I ${PLATFORM})
            if(PROFILE STREQUAL "spirv")
                set(PLATFORM_I LINUX)
            endif()
            set(BIN2C_PART "")
            if(ARGS_AS_HEADERS)
                set(BIN2C_PART BIN2C ${SHADER_FILE_NAME_WE}_${PROFILE_EXT})
            endif()
            _bgfx_shaderc_parse(
                CLI
                ${BIN2C_PART}
                ${ARGS_TYPE} ${PLATFORM_I} WERROR "$<$<CONFIG:Debug,RelWithDebInfo>:DEBUG>"
                FILE ${SHADER_FILE_ABSOLUTE}
                OUTPUT ${OUTPUT}
                PROFILE ${PROFILE}
                O 3                                    # (bgfx: 0 in Debug) always optimised
                VARYINGDEF ${ARGS_VARYING_DEF}
                INCLUDES ${BGFX_SHADER_INCLUDE_PATH} ${ARGS_INCLUDE_DIRS}
                DEFINES ${ARGS_DEFINES}
            )
            list(APPEND OUTPUTS ${OUTPUT})
            list(APPEND ALL_OUTPUTS ${OUTPUT})
            list(APPEND MKDIR_COMMANDS COMMAND ${CMAKE_COMMAND} -E make_directory ${ARGS_OUTPUT_DIR}/${PROFILE_PATH_EXT})
            list(APPEND COMMANDS COMMAND bgfx::shaderc ${CLI})
        endforeach()
        add_custom_command(
            OUTPUT ${OUTPUTS}
            COMMAND ${MKDIR_COMMANDS} ${COMMANDS}
            MAIN_DEPENDENCY ${SHADER_FILE_ABSOLUTE}
            DEPENDS ${ARGS_VARYING_DEF}
        )
    endforeach()
    if(DEFINED ARGS_OUT_FILES_VAR)
        set(${ARGS_OUT_FILES_VAR} ${ALL_OUTPUTS} PARENT_SCOPE)
    endif()
endfunction()
