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

#================ OUTPUT DIRECTORY SETUP ================
include(CMakeDependentOption)

if(NOT CMAKE_CONFIGURATION_TYPES)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
    endif()
    set(_cfgs "${CMAKE_BUILD_TYPE}")
else()
    set(_cfgs ${CMAKE_CONFIGURATION_TYPES})
endif()

set(_out_root "${CMAKE_BINARY_DIR}/out")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${_out_root}/$<IF:$<CONFIG:>,$<CONFIG>,${CMAKE_BUILD_TYPE}>/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${_out_root}/$<IF:$<CONFIG:>,$<CONFIG>,${CMAKE_BUILD_TYPE}>/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${_out_root}/$<IF:$<CONFIG:>,$<CONFIG>,${CMAKE_BUILD_TYPE}>/lib")

foreach(cfg IN LISTS _cfgs)
    string(TOUPPER "${cfg}" CFGU)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib")
endforeach()


# ================ EXTERNAL ================
# ================ GTEST ================
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(external/googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES FOLDER "External/GTEST")
set_target_properties(gtest_main PROPERTIES FOLDER "External/GTEST")

# ================ DirectXMath ================
add_subdirectory(external/DirectXMath EXCLUDE_FROM_ALL)

# ================ TBB ================
option(TBB_TEST "Build TBB tests" OFF)
option(TBB_VERIFY_DEPENDENCY_SIGNATURE "Verify TBB deps signature" OFF)
add_subdirectory(external/oneTBB)

set(TBB_TARGETS tbb tbbmalloc tbbmalloc_proxy)
foreach(tgt IN LISTS TBB_TARGETS)
    if(TARGET ${tgt})
        set_target_properties(${tgt} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}"
            ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}"
        )
        foreach(cfg IN LISTS _cfgs)
            string(TOUPPER "${cfg}" CFGU)
            set_target_properties(${tgt} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/bin"
                LIBRARY_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib"
                ARCHIVE_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib"
            )
        endforeach()
        set_target_properties(${tgt} PROPERTIES FOLDER "External/TBB")
    endif()
endforeach()


# ================ PROJECT LIBRARIES ===================
add_subdirectory(Source/Engine/Platform/Window)
add_subdirectory(Source/Engine/Foundation)

# ================ TESTS ===================
enable_testing()
add_subdirectory(Tests/Unit/Engine/Foundation)
add_subdirectory(Tests/Unit/Engine/Platform/Window)




# ====== STATIC ANALYZE (PVS-Studio) ======
set(PVS_STUDIO_PATH "C:/Program Files (x86)/PVS-Studio" CACHE PATH "")
set(PVS_STUDIO_CLI "${PVS_STUDIO_PATH}/PVS-Studio_Cmd.exe" CACHE FILEPATH "")
set(PLOG_CONVERTER "${PVS_STUDIO_PATH}/PlogConverter.exe" CACHE FILEPATH "")

include(${CMAKE_SOURCE_DIR}/CMake/PVS-Studio.cmake)

set(PVS_TARGETS
    Engine.Foundation
    Engine.Platform.Window
)

pvs_studio_add_target(
  TARGET DXEngine.analyze
  ANALYZE ${PVS_TARGETS}
  FORMAT tasklist
  LOG "${CMAKE_BINARY_DIR}/pvs-$<IF:$<CONFIG:>,$<CONFIG>,${CMAKE_BUILD_TYPE}>.tasks"
)
