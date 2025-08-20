cmake_minimum_required(VERSION 4.0)
project(DXEngine VERSION 0.0.1 LANGUAGES CXX)

#================ PROJECT SETUP ================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS FALSE)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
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

# ================ Main EXE ================
add_executable(DXEngine src/main.cpp)
target_include_directories(DXEngine PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(DXEngine PRIVATE cxx_std_23)
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT DXEngine)

# ================ Math LIB ================
set(MATH_DIR "src/math")
file(GLOB MATH_IXX_FILES "${MATH_DIR}/*.ixx")
add_library(Math STATIC ${MATH_IXX_FILES})
target_compile_features(Math PRIVATE cxx_std_23)

# ================ LINKS ================
target_link_libraries(DXEngine PRIVATE Math)
