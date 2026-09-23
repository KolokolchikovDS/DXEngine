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


if(CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release;RelWithDebInfo" CACHE STRING "Allowed build types" FORCE)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Choose the type of build." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo")
endif()

if(MSVC)
    add_link_options(/IGNORE:4099)
    set(CMAKE_STATIC_LINKER_FLAGS "${CMAKE_STATIC_LINKER_FLAGS} /IGNORE:4099")
endif()

if(MSVC)
    string(REPLACE "/Ob2" "" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
    string(REPLACE "/Ob2" "" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
    string(REPLACE "/Ob2" "" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    string(REPLACE "/Ob2" "" CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO}")
endif()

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

include("${CMAKE_SOURCE_DIR}/CMake/EngineModules.cmake")

#================ SUBDIRECTORY ================
add_subdirectory(External SYSTEM)
add_subdirectory(Resources)
add_subdirectory(Source)

if(MSVC)
    set_property(DIRECTORY External PROPERTY COMPILE_OPTIONS "/w") 
endif()

#================ COMPILE OPTIONS ================
include(Cmake/ProjectOptions.cmake)

engine_collect_targets_recursive(TEST_TARGETS Source)

engine_apply_options_to_targets(${ENGINE_TARGETS})
engine_apply_options_to_targets(${TEST_TARGETS})


#================ COPY EXTERNAL DLLs ================
add_custom_target(CopyPixDll ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:WinPixEventRuntime>"
    "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<TARGET_FILE_NAME:WinPixEventRuntime>"
    COMMENT "Copying WinPixEventRuntime.dll to output bin directory"
)
set_target_properties(CopyPixDll PROPERTIES FOLDER "Internal")

# ================ COPY STREAMLINE (DLSS) DLLs ================
set(STREAMLINE_BIN_DIR "${CMAKE_SOURCE_DIR}/External/Streamline/bin/x64")

add_custom_target(CopyStreamlineDll ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/sl.interposer.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sl.interposer.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/sl.common.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sl.common.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/sl.dlss.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sl.dlss.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/nvngx_dlss.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/nvngx_dlss.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/sl.dlss_d.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sl.dlss_d.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/nvngx_dlssd.dll" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/nvngx_dlssd.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${STREAMLINE_BIN_DIR}/nvngx_dlss.license.txt" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/nvngx_dlss.license.txt"
    COMMENT "Copying Streamline (DLSS, DLSS-RR) runtime files to output bin directory"
)
set_target_properties(CopyStreamlineDll PROPERTIES FOLDER "Internal")

foreach(tgt IN LISTS ENGINE_TARGETS TEST_TARGETS)
    if(TARGET ${tgt})
        add_dependencies(${tgt} CopyPixDll)
        add_dependencies(${tgt} CopyStreamlineDll)
    endif()
endforeach()