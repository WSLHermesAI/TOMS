# The slow work on pictures -- decoding PNG / JPG, making a sky's light (gltf_environment.cpp) -- compiled optimised in the
# Debug build too, as the third-party libraries are (cmake/TomsDependencies.cmake, the same switch): unoptimised, the 3D
# town's sky alone took 6 s the first time (docs/gameplay/39_TOWN_3D.md §4.0). A folder of its own: the flags of a
# configuration belong to a folder. Its objects go into toms_engine.
if(MSVC AND TOMS_DEBUG_OPTIMIZE_DEPS)
    string(REPLACE "/Od" "/O2 /Ob2" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Ob0" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()
add_library(toms_pictures OBJECT ${TOMS_CORE_SRC}/engine/gltf_environment.cpp ${TOMS_CORE_SRC}/engine/stb_image_impl.cpp)
toms_target_defaults(toms_pictures)
target_include_directories(toms_pictures PRIVATE ${TOMS_THIRD_PARTY_DIR}/stb)
target_link_libraries(toms_pictures PRIVATE glm::glm)
set_target_properties(toms_pictures PROPERTIES FOLDER "toms")
