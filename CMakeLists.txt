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
set_target_properties(gtest PROPERTIES FOLDER "ThirdParty")
set_target_properties(gtest_main PROPERTIES FOLDER "ThirdParty")
# ================ DirectXMath ================
add_subdirectory(thirdparty/DirectXMath EXCLUDE_FROM_ALL)
set_target_properties(DirectXMath PROPERTIES FOLDER "ThirdParty")



# ================ APP ================
add_executable(App src/App/main.cpp)
target_include_directories(App PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(App PRIVATE cxx_std_23)
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT App)
set_target_properties(App PROPERTIES FOLDER "App")

# ================ Math ================
set(MATH_DIR_SRC "src/Math/Math")
file(GLOB MATH_CPP_FILES "${MATH_DIR_SRC}/*.cpp")
file(GLOB MATH_IXX_FILES "${MATH_DIR_SRC}/*.ixx")
set(MATH_FILES ${MATH_CPP_FILES} ${MATH_IXX_FILES})
add_library(Math ${MATH_FILES})
target_compile_features(Math PRIVATE cxx_std_23)
set_target_properties(Math PROPERTIES FOLDER "Math")
# ================ Math Test ================
file(GLOB_RECURSE TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/Math/MathTest/*.test.cpp")
add_executable(MathTest src/Math/MathTest/main.cpp ${TEST_FILES})
set_target_properties(MathTest PROPERTIES FOLDER "Math")
target_include_directories(MathTest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/googletest/include)


# ================ LINKS ================
target_link_libraries(App PRIVATE Math)
target_link_libraries(Math PUBLIC DirectXMath)
target_link_libraries(MathTest PRIVATE gtest_main)
target_link_libraries(MathTest PRIVATE Math)