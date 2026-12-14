# TomsDependencies.cmake -- third-party libraries, fetched from GitHub at configure time.
#
# The first configure downloads and builds bgfx (+ bx, bimg, shaderc), SDL3 and Dear ImGui.
# That needs git and internet access, and takes a few minutes. Versions are pinned so every
# machine builds the same thing.
#
# The SOURCES are downloaded once into TOMS_DEPS_DIR and shared by every preset (windows-debug,
# windows-release, web, android ...); only the compiled output stays per preset in
# <build>/_deps. After a library has been downloaded at its pinned tag, <name>.tag next to it
# records that tag, and every later configure -- any preset -- uses the folder as it is
# (FETCHCONTENT_SOURCE_DIR_<NAME>) without running git on it. Changing a GIT_TAG below downloads
# that library again, once.
#
# A lock serializes the downloads: Visual Studio reconfigures its preset on its own whenever a
# CMake file changes, and two configures cloning into the same folder at once would wreck it.
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# The Debug build's third-party libraries are compiled optimised (the owner, 2026-12-02; docs/engine/25_PERFORMANCE.md
# §4b): unoptimised, RmlUi alone cost 7 ms a frame on the main screen. Only the libraries fetched below: the game's own
# code stays /Od (stepped through in the debugger). /O2 /Ob2 for /Od /Ob0, and /RTC1 dropped (it cannot go with /O2); the
# runtime (/MDd) and _DEBUG stay, so the libraries and the game still share one STL (_ITERATOR_DEBUG_LEVEL). Restored at
# the end of this file. TOMS_DEBUG_OPTIMIZE_DEPS=OFF: every library unoptimised in Debug, as before.
option(TOMS_DEBUG_OPTIMIZE_DEPS "Compile the third-party libraries optimised in the Debug build (MSVC)" ON)
set(_toms_saved_c_flags_debug "${CMAKE_C_FLAGS_DEBUG}")
set(_toms_saved_cxx_flags_debug "${CMAKE_CXX_FLAGS_DEBUG}")
if(MSVC AND TOMS_DEBUG_OPTIMIZE_DEPS)
    foreach(_toms_lang C CXX)
        string(REPLACE "/Od" "/O2 /Ob2" _toms_f "${CMAKE_${_toms_lang}_FLAGS_DEBUG}")
        string(REPLACE "/RTC1" "" _toms_f "${_toms_f}")
        string(REPLACE "/Ob0" "" _toms_f "${_toms_f}")   # (Debug's "no inlining": /Ob2 above)
        set(CMAKE_${_toms_lang}_FLAGS_DEBUG "${_toms_f}")
    endforeach()
    message(STATUS "[toms] Debug: third-party libraries compiled optimised (${CMAKE_CXX_FLAGS_DEBUG})")
endif()
set(TOMS_DEPS_DIR "${CMAKE_SOURCE_DIR}/Build/_deps-src" CACHE PATH
    "Downloaded third-party sources, shared by every preset (outside the repo to share across clones)")
file(MAKE_DIRECTORY "${TOMS_DEPS_DIR}")
file(LOCK "${TOMS_DEPS_DIR}/.lock" GUARD FILE TIMEOUT 1800 RESULT_VARIABLE _toms_deps_lock)
if(_toms_deps_lock)
    message(FATAL_ERROR "[toms] could not lock ${TOMS_DEPS_DIR}/.lock: ${_toms_deps_lock}")
endif()

# toms_declare_dep(<name> <git repository> <tag> [more FetchContent_Declare arguments])
function(toms_declare_dep name repo tag)
    set(dir "${TOMS_DEPS_DIR}/${name}")
    string(TOUPPER "${name}" up)
    set(have "")
    if(EXISTS "${TOMS_DEPS_DIR}/${name}.tag")
        file(READ "${TOMS_DEPS_DIR}/${name}.tag" have)
        string(STRIP "${have}" have)
    endif()
    if(have STREQUAL tag AND EXISTS "${dir}")
        # Already downloaded at this tag: use it as it is (no git, no network).
        set(FETCHCONTENT_SOURCE_DIR_${up} "${dir}" PARENT_SCOPE)
    endif()
    FetchContent_Declare(${name}
        GIT_REPOSITORY ${repo}
        GIT_TAG        ${tag}
        GIT_SHALLOW    TRUE
        SOURCE_DIR     "${dir}"
        ${ARGN})
    set_property(GLOBAL PROPERTY TOMS_DEP_TAG_${name} "${tag}")
endfunction()

# After FetchContent_MakeAvailable: remember the tag each library now has on disk.
function(toms_deps_fetched)
    foreach(name IN LISTS ARGN)
        get_property(tag GLOBAL PROPERTY TOMS_DEP_TAG_${name})
        file(WRITE "${TOMS_DEPS_DIR}/${name}.tag" "${tag}\n")
    endforeach()
endfunction()

# ---- bgfx (through bgfx.cmake, which also builds the shaderc tool) ----
set(BGFX_BUILD_EXAMPLES        OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_EXAMPLE_COMMON  OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TESTS           OFF CACHE BOOL "" FORCE)
set(BGFX_INSTALL               OFF CACHE BOOL "" FORCE)
set(BGFX_CUSTOM_TARGETS        OFF CACHE BOOL "" FORCE)
if((WEB OR ANDROID) AND TOMS_HOST_SHADERC)
    # Web/Android build with a host shaderc (cmake/TomsPrerequisites.cmake found one): build no bgfx
    # tools for wasm/Android at all (an Android shaderc could not run here), and point bgfx::shaderc at
    # the host executable. It must exist before bgfx.cmake
    # is processed, because bgfx.cmake only defines bgfx_compile_shaders() if bgfx::shaderc exists.
    add_executable(bgfx::shaderc IMPORTED GLOBAL)
    set_target_properties(bgfx::shaderc PROPERTIES IMPORTED_LOCATION "${TOMS_HOST_SHADERC}")
    set(_toms_bgfx_tools OFF)
else()
    set(_toms_bgfx_tools ON)   # desktop, or web without a host shaderc (shaderc.js under node)
endif()
set(BGFX_BUILD_TOOLS           ${_toms_bgfx_tools} CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS_SHADER    ${_toms_bgfx_tools} CACHE BOOL "" FORCE)   # shaderc: compiles shaders/*.sc
set(BGFX_BUILD_TOOLS_BIN2C     OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS_GEOMETRY  OFF CACHE BOOL "" FORCE)   # geometryc: turn on for 3D models
# texturec: the desktop builds it (with bimg_encode's astc-encoder) so the web build can make the atlas pages' ASTC
# copies on this machine (tools/web/file_plan.py --texturec; docs/engine/26 §4.6)
set(BGFX_BUILD_TOOLS_TEXTURE   ${_toms_bgfx_tools} CACHE BOOL "" FORCE)
toms_declare_dep(bgfx https://github.com/bkaradzic/bgfx.cmake.git v1.161.9510-579 GIT_PROGRESS   TRUE)

# ---- SDL3 (window, input and the main loop of the game executable) ----
set(SDL_SHARED       OFF CACHE BOOL "" FORCE)
set(SDL_STATIC       ON  CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES     OFF CACHE BOOL "" FORCE)
toms_declare_dep(SDL3 https://github.com/libsdl-org/SDL.git release-3.4.8 GIT_PROGRESS   TRUE)

# ---- Dear ImGui: the same version the old build pins (the game's debug windows use its API) ----
toms_declare_dep(imgui https://github.com/ocornut/imgui.git v1.90.9)

# ---- glm: node.h needs it. The old build found it through the GLM_DIR environment variable
# (a hand-installed copy); fetching it removes that hidden prerequisite. Header-only.
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
toms_declare_dep(glm https://github.com/g-truc/glm.git 1.0.1)

# ---- cgltf: glTF 2.0 (.gltf / .glb) parsing for 3D models (src/core/engine/gltf_model.*, docs/engine/08_GLTF.md).
# One header (MIT). SOURCE_SUBDIR points at a folder without a CMakeLists.txt, so FetchContent only
# downloads it (its own CMakeLists builds cgltf's tests).
toms_declare_dep(cgltf https://github.com/jkuhlmann/cgltf.git v1.15 SOURCE_SUBDIR "no-cmake")

# The web: WebGPU only (the owner, 2026-12-03: "now only consider WebGPU, no more WebGL"; docs/engine/27 §5). Until then
# WebGL2 was the fallback (Q3 2026-10-21). bgfx.cmake's option brings Dawn's emdawnwebgpu port in at link time; bgfx's
# config.h leaves WebGPU out on Emscripten unless it is defined, and defining one renderer turns the platform's defaults
# (GLES = WebGL2) off.
if(EMSCRIPTEN)
    set(TOMS_WEB_WEBGPU ON CACHE BOOL "The web build draws with WebGPU (the only renderer on the web)" FORCE)
    set(BGFX_CONFIG_RENDERER_WEBGPU ON CACHE BOOL "" FORCE)
endif()
FetchContent_MakeAvailable(bgfx SDL3 imgui glm cgltf)
toms_deps_fetched(bgfx SDL3 imgui glm cgltf)
if(EMSCRIPTEN AND TOMS_WEB_WEBGPU AND TARGET bgfx)
    target_compile_definitions(bgfx PUBLIC BGFX_CONFIG_RENDERER_WEBGPU=1)   # (alone: no WebGL2 backend)
    target_compile_options(bgfx PRIVATE "--use-port=emdawnwebgpu")   # webgpu/webgpu.h for renderer_webgpu.cpp
    # bgfx 1.161: renderer_webgpu.cpp gives a 64-bit 1ull to a size_t field, an error on 32-bit wasm (C++11 narrowing)
    target_compile_options(bgfx PRIVATE "-Wno-c++11-narrowing")
endif()

# ---- Jolt Physics (MIT): rigid-body simulation for glTF files with KHR_physics_rigid_bodies
# (src/core/engine/gltf_physics.*, docs/engine/08_GLTF.md §7). Only the targets that link toms_physics build it (the
# game does not, yet): EXCLUDE_FROM_ALL. Cross-platform determinism on, so a simulation gives the same result on
# every machine and in the tests; the plain SSE4.2 instruction set, so it runs on any x64 CPU.
set(TARGET_UNIT_TESTS                  OFF CACHE BOOL "" FORCE)
set(TARGET_HELLO_WORLD                 OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST            OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES                     OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER                      OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL                     OFF CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY    OFF CACHE BOOL "" FORCE)   # the rest of TOMS uses the DLL runtime (/MD)
set(INTERPROCEDURAL_OPTIMIZATION       OFF CACHE BOOL "" FORCE)
set(CROSS_PLATFORM_DETERMINISTIC       ON  CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE      OFF CACHE BOOL "" FORCE)
set(FLOATING_POINT_EXCEPTIONS_ENABLED  OFF CACHE BOOL "" FORCE)
set(ENABLE_OBJECT_STREAM               OFF CACHE BOOL "" FORCE)
foreach(_jolt_isa USE_AVX USE_AVX2 USE_AVX512 USE_LZCNT USE_TZCNT USE_F16C USE_FMADD)
    set(${_jolt_isa} OFF CACHE BOOL "" FORCE)
endforeach()
# The web: every target is built with -msimd128 (CMakePresets.json), and with __wasm_simd128__ Jolt takes its SSE code
# path, which needs Emscripten's SSE headers (-msse4.2). USE_WASM_SIMD adds both to Jolt; off, Jolt fails to compile
# ("unknown type name '__m128'", "use of undeclared identifier '_mm_set_ss'").
if(EMSCRIPTEN)
    set(USE_WASM_SIMD ON CACHE BOOL "" FORCE)
endif()
toms_declare_dep(JoltPhysics https://github.com/jrouwe/JoltPhysics.git v5.6.0 SOURCE_SUBDIR Build EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(JoltPhysics)
toms_deps_fetched(JoltPhysics)
if(TARGET Jolt)
    set_target_properties(Jolt PROPERTIES FOLDER "third_party/jolt")
endif()

# bgfx fix (Android): an app that comes back from the background gets a NEW surface (ANativeWindow).
# bgfx::reset() passes it on (SwapChain::nwh), but GlContext::resize() rebuilt the EGL surface on the
# window it was created with, so every frame after a resume failed with EGL_BAD_SURFACE. Take the new
# window when there is one. Applied to the fetched source at configure time; checks first, so it is
# written once and a re-configure leaves the file (and the build) alone.
set(_toms_egl "${bgfx_SOURCE_DIR}/bgfx/src/glcontext_egl.cpp")
if(EXISTS "${_toms_egl}")
    file(READ "${_toms_egl}" _toms_egl_src)
    if(NOT _toms_egl_src MATCHES "TOMS: surface recreated on resume")
        set(_toms_egl_old "#\tif BX_PLATFORM_ANDROID\n\t\tif (m_ownsContext\n")
        set(_toms_egl_new "#\tif BX_PLATFORM_ANDROID\n\t\tif (NULL != _swapChain.nwh) { m_nwh = (EGLNativeWindowType)_swapChain.nwh; }   // TOMS: surface recreated on resume\n\t\tif (m_ownsContext\n")
        string(FIND "${_toms_egl_src}" "${_toms_egl_old}" _toms_egl_at)
        if(_toms_egl_at EQUAL -1)
            message(WARNING "[toms] bgfx changed: the Android resume fix in cmake/TomsDependencies.cmake no longer applies (${_toms_egl})")
        else()
            string(REPLACE "${_toms_egl_old}" "${_toms_egl_new}" _toms_egl_src "${_toms_egl_src}")
            file(WRITE "${_toms_egl}" "${_toms_egl_src}")
            message(STATUS "[toms] bgfx: applied the Android resume fix to glcontext_egl.cpp")
        endif()
    endif()
endif()

# bgfx fix (WebGPU in the browser): its GPU frame timer opens an empty compute pass with only a start timestamp
# (endOfPassWriteIndex = WGPU_QUERY_SET_INDEX_UNDEFINED), and the browser's binding passes that on as 4294967295: every
# command buffer is rejected and nothing is drawn. The game does not use the GPU timer: off on Emscripten.
# (the file the bgfx target compiles: a preset made before the shared Build/_deps-src may still build its own copy)
set(_toms_wgpu "${bgfx_SOURCE_DIR}/bgfx/src/renderer_webgpu.cpp")
if(TARGET bgfx)
    get_target_property(_toms_bgfx_srcs bgfx SOURCES)
    foreach(_toms_s IN LISTS _toms_bgfx_srcs)
        if(_toms_s MATCHES "renderer_webgpu\.cpp$")
            set(_toms_wgpu "${_toms_s}")
        endif()
    endforeach()
endif()
if(EXISTS "${_toms_wgpu}")
    file(READ "${_toms_wgpu}" _toms_wgpu_src)
    if(NOT _toms_wgpu_src MATCHES "TOMS: no GPU timer on the web")
        set(_toms_wgpu_old "m_supported = isFeatureSupported(WGPUFeatureName_TimestampQuery);")
        set(_toms_wgpu_new "m_supported = !BX_PLATFORM_EMSCRIPTEN && isFeatureSupported(WGPUFeatureName_TimestampQuery);   // TOMS: no GPU timer on the web")
        string(FIND "${_toms_wgpu_src}" "${_toms_wgpu_old}" _toms_wgpu_at)
        if(_toms_wgpu_at EQUAL -1)
            message(WARNING "[toms] bgfx changed: the WebGPU timer fix in cmake/TomsDependencies.cmake no longer applies (${_toms_wgpu})")
        else()
            string(REPLACE "${_toms_wgpu_old}" "${_toms_wgpu_new}" _toms_wgpu_src "${_toms_wgpu_src}")
            file(WRITE "${_toms_wgpu}" "${_toms_wgpu_src}")
            message(STATUS "[toms] bgfx: applied the WebGPU timer fix to renderer_webgpu.cpp")
        endif()
    endif()
endif()

# ---- RmlUi (the game UI, HTML/CSS-like), docs/gameplay/01_RMLUI.md ----
# Desktop: FreeType draws the text from font files (assets/media/fonts/NotoSansCJKtc-TOMS.otf by
# default, tools/make_ui_font.py; per-language fonts from text.json). Web: no FreeType and no font
# file -- the browser draws the text (src/engine/src/rml_canvas_font.*).
set(BUILD_SHARED_LIBS      OFF CACHE BOOL "" FORCE)   # RmlUi defaults to shared; we link statically
if(EMSCRIPTEN)
    set(RMLUI_FONT_ENGINE  "none" CACHE STRING "" FORCE)
else()
    foreach(_ft ZLIB BZIP2 PNG HARFBUZZ BROTLI)
        set(FT_DISABLE_${_ft} ON CACHE BOOL "" FORCE) # plain TrueType/OpenType, no extra deps
    endforeach()
    toms_declare_dep(freetype https://github.com/freetype/freetype.git VER-2-14-3)
    FetchContent_MakeAvailable(freetype)
    toms_deps_fetched(freetype)
    # RmlUi only needs the target Freetype::Freetype to exist (its find_package is not REQUIRED).
    if(NOT TARGET Freetype::Freetype)
        add_library(Freetype::Freetype ALIAS freetype)
    endif()
    set(RMLUI_FONT_ENGINE  "freetype" CACHE STRING "" FORCE)
endif()

set(RMLUI_SAMPLES              OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING              OFF CACHE BOOL "" FORCE)
set(RMLUI_LUA_BINDINGS         OFF CACHE BOOL "" FORCE)
set(RMLUI_SVG_PLUGIN           OFF CACHE BOOL "" FORCE)
set(RMLUI_LOTTIE_PLUGIN        OFF CACHE BOOL "" FORCE)
set(RMLUI_PRECOMPILED_HEADERS  OFF CACHE BOOL "" FORCE)
toms_declare_dep(rmlui https://github.com/mikke89/RmlUi.git 6.3)
FetchContent_MakeAvailable(rmlui)
toms_deps_fetched(rmlui)
# ---- libwebp (BSD): decoding WebP pictures. The web build packs the atlas pages as WebP (quality 90, about a fifth of
# the PNGs' size; tools/web/pack_webp.py, docs/project: the web build); src/core/engine/image_decode.cpp reads them.
# Only the decode-only library is built (webpdecoder): EXCLUDE_FROM_ALL, no tools, no encoder.
foreach(_webp_opt WEBP_BUILD_ANIM_UTILS WEBP_BUILD_CWEBP WEBP_BUILD_DWEBP WEBP_BUILD_GIF2WEBP WEBP_BUILD_IMG2WEBP
                  WEBP_BUILD_VWEBP WEBP_BUILD_WEBPINFO WEBP_BUILD_LIBWEBPMUX WEBP_BUILD_WEBPMUX WEBP_BUILD_EXTRAS
                  WEBP_BUILD_WEBP_JS WEBP_BUILD_FUZZTEST WEBP_USE_THREAD)
    set(${_webp_opt} OFF CACHE BOOL "" FORCE)
endforeach()
if(EMSCRIPTEN)
    set(WEBP_ENABLE_SIMD OFF CACHE BOOL "" FORCE)   # its SSE paths would need Emscripten's SSE headers
endif()
toms_declare_dep(libwebp https://github.com/webmproject/libwebp.git v1.5.0 EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(libwebp)
toms_deps_fetched(libwebp)
foreach(_t webpdecoder webp sharpyuv)
    if(TARGET ${_t})
        set_target_properties(${_t} PROPERTIES FOLDER "third_party/libwebp")
    endif()
endforeach()

# ---- SQLite (public domain): auto-play's play record, one run.sqlite a run (docs/gameplay/34 §6, Q192). The official
# amalgamation (sqlite3.c + sqlite3.h), pinned by its hash; downloaded once into TOMS_DEPS_DIR like the others.
set(_toms_sqlite_url "https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip")
set(_toms_sqlite_dir "${TOMS_DEPS_DIR}/sqlite3")
if(EXISTS "${_toms_sqlite_dir}/sqlite3.c")
    set(FETCHCONTENT_SOURCE_DIR_SQLITE3 "${_toms_sqlite_dir}")
endif()
FetchContent_Declare(sqlite3
    URL      ${_toms_sqlite_url}
    URL_HASH SHA256=1d3049dd0f830a025a53105fc79fd2ab9431aea99e137809d064d8ee8356b032
    SOURCE_DIR "${_toms_sqlite_dir}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(sqlite3)
add_library(toms_sqlite STATIC "${_toms_sqlite_dir}/sqlite3.c")
target_include_directories(toms_sqlite PUBLIC "${_toms_sqlite_dir}")
target_compile_definitions(toms_sqlite PRIVATE SQLITE_OMIT_LOAD_EXTENSION SQLITE_DQS=0 SQLITE_DEFAULT_MEMSTATUS=0)
if(MSVC)
    target_compile_options(toms_sqlite PRIVATE /w)   # third-party code: its warnings are not ours
else()
    target_compile_options(toms_sqlite PRIVATE -w)
endif()
set_target_properties(toms_sqlite PROPERTIES FOLDER "third_party/sqlite")

file(LOCK "${TOMS_DEPS_DIR}/.lock" RELEASE)   # downloads done: other configures may go on
foreach(_t freetype rmlui rmlui_core rmlui_debugger)
    if(TARGET ${_t})
        set_target_properties(${_t} PROPERTIES FOLDER "third_party/rmlui")
    endif()
endforeach()

# ---- shaderc is a BUILD TOOL when it is not imported (the "no host shaderc" fallback) ----------------
# In that case bgfx.cmake builds shaderc for the TARGET (wasm) and CMake runs it through node to compile
# shaders. Two flags are required for that to work, and they must NOT be global:
#   -sNODERAWFS=1        without it the tool runs in Emscripten's virtual FS and cannot open the real
#                        source files it is asked to compile ("Unable to open file .../vs_sprite.sc").
#                        It conflicts with the game's --preload-file, so it belongs on this target only.
#   -sALLOW_MEMORY_GROWTH=1  glslang/tint need more than a fixed heap; without growth a real shader
#                        crashes with "RuntimeError: memory access out of bounds".
# A host (desktop) shaderc -- what the Windows flow builds and imports -- needs neither.
if(EMSCRIPTEN AND TARGET shaderc)
    target_link_options(shaderc PRIVATE -sNODERAWFS=1 -sALLOW_MEMORY_GROWTH=1)
    message(STATUS "[toms] shaderc: wasm build tool gets -sNODERAWFS=1 -sALLOW_MEMORY_GROWTH=1")
endif()

# bgfx.cmake always defines bimg_encode (texture encoders, used only by the texturec tool) and so
# `cmake --build` compiles it. Its etcpak sources use x86-only intrinsics that do not exist in
# wasm, so the web build failed there (2026-09-25, WSL). Nothing we ship encodes textures at
# runtime: keep it out of the default build. A target that really needs it still pulls it in.
if(TARGET bimg_encode)
    set_target_properties(bimg_encode PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()

# MSVC 14.52 (VS 2026, 2026-12) stops on dav1d's stdatomic.h shim (`__has_include_next` undefined, error C7780): its C
# files get a forced include that defines it as 0 (cmake/msvc_has_include_next.h; the third-party file is not touched).
if(MSVC AND TARGET bimg_decode)
    target_compile_options(bimg_decode PRIVATE "$<$<COMPILE_LANGUAGE:C>:/FI${CMAKE_SOURCE_DIR}/cmake/msvc_has_include_next.h>")
endif()

if(TARGET SDL3::SDL3-static)
    set(TOMS_SDL3_TARGET SDL3::SDL3-static)
else()
    set(TOMS_SDL3_TARGET SDL3::SDL3)
endif()

# Keep the Visual Studio solution explorer tidy.
foreach(_t bgfx bx bimg bimg_decode bimg_encode shaderc fcpp glslang glsl-optimizer spirv-opt spirv-cross)
    if(TARGET ${_t})
        set_target_properties(${_t} PROPERTIES FOLDER "third_party/bgfx")
    endif()
endforeach()

# (the Debug flags back as they were: the game's own code, added after this file, stays unoptimised in Debug)
set(CMAKE_C_FLAGS_DEBUG "${_toms_saved_c_flags_debug}")
set(CMAKE_CXX_FLAGS_DEBUG "${_toms_saved_cxx_flags_debug}")
