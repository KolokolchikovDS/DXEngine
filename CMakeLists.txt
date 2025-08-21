cmake_minimum_required(VERSION 3.5.0)
project(DXEngine VERSION 0.0.1 LANGUAGES CXX)

#================ PROJECT SETUP ================
set(CMAKE_CXX_STANDARD 23)
set(BUILD_SHARED_LIBS NO)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS FALSE)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN TRUE)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)


#================ OUTPUT DIRECTORY ================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER ${config} config_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_upper} ${CMAKE_BINARY_DIR}/bin/${config})
endforeach()

# ================ THIRD PARTY ================
# ================ GTEST ================
set(gtest_force_shared_crt on)
add_subdirectory(thirdparty/googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES VS_GLOBAL_ProjectType "Utility")
set_target_properties(gtest_main PROPERTIES VS_GLOBAL_ProjectType "Utility")
mark_as_advanced(gtest gtest_main)
set_target_properties(gtest PROPERTIES FOLDER "ThirdParty")
set_target_properties(gtest_main PROPERTIES FOLDER "ThirdParty")

# ================ Main EXE ================
add_executable(App src/main.cpp)
target_include_directories(App PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(App PRIVATE cxx_std_23)
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT App)

# ================ Math LIB ================
set(MATH_DIR "src/math")
file(GLOB MATH_IXX_FILES "${MATH_DIR}/*.ixx")
add_library(Math ${MATH_IXX_FILES})
target_compile_features(Math PRIVATE cxx_std_23)

# ================ LINKS ================
target_link_libraries(App PRIVATE Math)
target_link_libraries(App PRIVATE gtest_main)
