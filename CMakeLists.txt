cmake_minimum_required(VERSION 3.20)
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

# =============================================
# ================ THIRD PARTY ================
# =============================================

# ================ GTEST ================
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(thirdparty/googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES FOLDER "ThirdParty/GTEST")
set_target_properties(gtest_main PROPERTIES FOLDER "ThirdParty/GTEST")

# ================ DirectXMath ================
add_subdirectory(thirdparty/DirectXMath EXCLUDE_FROM_ALL)

# ================ TBB ================
option(TBB_TEST "Build TBB tests" OFF)
option(TBB_VERIFY_DEPENDENCY_SIGNATURE "Verify TBB deps signature" OFF)
add_subdirectory(thirdparty/oneTBB)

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
        set_target_properties(${tgt} PROPERTIES FOLDER "ThirdParty/TBB")
    endif()
endforeach()

# =============================================
# ================ OWN LIBS ===================
# =============================================
add_subdirectory(src/Core/CoreTypes)

add_subdirectory(src/Utils/FileSystem)
add_subdirectory(src/Utils/FileSystemTest)
add_subdirectory(src/Utils/Logger)
add_subdirectory(src/Utils/LoggerTest)
add_subdirectory(src/Utils/Timer)
add_subdirectory(src/Utils/TimerTest)
add_subdirectory(src/Utils/EventSystem)
add_subdirectory(src/Utils/EventSystemTest)
add_subdirectory(src/Utils/Random)
add_subdirectory(src/Utils/RandomTest)
add_subdirectory(src/Utils/Math)
add_subdirectory(src/Utils/MathTest)

add_subdirectory(src/App/Window)
add_subdirectory(src/App/WindowTest)
add_subdirectory(src/App/App)