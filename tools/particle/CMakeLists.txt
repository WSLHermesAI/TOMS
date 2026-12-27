# tools/particle -- particle effect tooling (docs/engine/07_PARTICLES.md).
#
#   toms_fx           the runtime (src/core/engine/particle/) on its own, without the game:
#                     what the editor simulates and draws effects with, so it matches the game
#   particle_editor   Qt 6 editor for .particle files (qt/); `particle_editor --headless check x.particle`
#
# Added from the root CMakeLists.txt (desktop builds); the editor needs Qt 6 Widgets.
# (the runtime library itself is the common library's: src/core/engine/CMakeLists.txt)

if(ATLAS_BUILD_EDITOR AND TARGET Qt6::Widgets AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/qt/CMakeLists.txt")
    add_subdirectory(qt)
endif()
