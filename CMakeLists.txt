cmake_minimum_required(VERSION 4.0.0)
project(DXEngine VERSION 0.0.1 LANGUAGES CXX)

#================ PROJECT SETUP ================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS FALSE)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN TRUE)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)


#================ OUTPUT DIRECTORY SETUP ================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER ${config} config_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
endforeach()

# =============================================
# ================ THIRD PARTY ================
# =============================================

# ================ GTEST ================
set(gtest_force_shared_crt on)
add_subdirectory(thirdparty/googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES FOLDER "ThirdParty/GTEST")
set_target_properties(gtest_main PROPERTIES FOLDER "ThirdParty/GTEST")

# ================ DirectXMath ================
add_subdirectory(thirdparty/DirectXMath EXCLUDE_FROM_ALL)

# ================ TBB ================
option(TBB_TEST OFF)
option(TBB_VERIFY_DEPENDENCY_SIGNATURE OFF)
add_subdirectory(thirdparty/oneTBB)
set(TBB_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")
set(TBB_TARGETS tbb tbbmalloc tbbmalloc_proxy)

foreach(cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${cfg}" cfg_upper)
    foreach(tgt IN LISTS TBB_TARGETS)
        if (TARGET ${tgt})
            set_property(TARGET ${tgt} PROPERTY
                "RUNTIME_OUTPUT_DIRECTORY_${cfg_upper}" "${TBB_OUTPUT_DIR}/${cfg}"
            )
            set_property(TARGET ${tgt} PROPERTY
                "LIBRARY_OUTPUT_DIRECTORY_${cfg_upper}" "${TBB_OUTPUT_DIR}/${cfg}"
            )
            set_property(TARGET ${tgt} PROPERTY
                "ARCHIVE_OUTPUT_DIRECTORY_${cfg_upper}" "${TBB_OUTPUT_DIR}/${cfg}"
            )
        else()
            message(VERBOSE "TBB target '${tgt}' not found (yet). Skipping property set for configuration ${cfg}.")
        endif()
    endforeach()
endforeach()

foreach(tgt IN LISTS TBB_TARGETS)
    if (TARGET ${tgt})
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
