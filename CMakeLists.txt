cmake_minimum_required(VERSION 3.30)
project(DXEngine VERSION 0.0.1 LANGUAGES CXX)

#================ PROJECT SETUP ================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
enable_testing()


include(Cmake/SetOutput.cmake)

#================ OUTPUT DIRECTORY SETUP ================
if(NOT CMAKE_CONFIGURATION_TYPES)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
    endif()
endif()

set(_out_root "${CMAKE_BINARY_DIR}/out")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${_out_root}/$<CONFIG>/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${_out_root}/$<CONFIG>/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${_out_root}/$<CONFIG>/lib")

#================ COPY SHADERS ================
set(SHADERS_SRC_DIR "${CMAKE_SOURCE_DIR}/Source/Shaders")

set(OUT_BIN_DIR "${_out_root}/$<CONFIG>/bin")

add_custom_target(copy_shaders ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${OUT_BIN_DIR}/Shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${SHADERS_SRC_DIR}" "${OUT_BIN_DIR}/Shaders"
    COMMENT "Copying shaders to ${OUT_BIN_DIR}/Shaders"
    VERBATIM
)

set_target_properties(copy_shaders PROPERTIES FOLDER "Tools")

#================ SUBDIRECTORY ================
add_subdirectory(External)
add_subdirectory(Source)
add_subdirectory(Tests)

#================ COMPILE OPTIONS ================
include(Cmake/ProjectOptions.cmake)

engine_collect_targets_recursive(ENGINE_TARGETS Tests)
engine_collect_targets_recursive(TEST_TARGETS Source)

engine_apply_options_to_targets(${ENGINE_TARGETS})
engine_apply_options_to_targets(${TEST_TARGETS})