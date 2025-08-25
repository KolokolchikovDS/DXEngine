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

# ================ GTEST ================
set(gtest_force_shared_crt on)
add_subdirectory(thirdparty/googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES FOLDER "ThirdParty")
set_target_properties(gtest_main PROPERTIES FOLDER "ThirdParty")
# ================ DirectXMath ================
add_subdirectory(thirdparty/DirectXMath EXCLUDE_FROM_ALL)
set_target_properties(DirectXMath PROPERTIES FOLDER "ThirdParty")
# ================ TBB ================
find_package(TBB REQUIRED tbb)

# ================ Own Libs ================
add_subdirectory(src/Utils/Logger)
add_subdirectory(src/Utils/LoggerTest)
add_subdirectory(src/App/Window)
add_subdirectory(src/App/WindowTest)
add_subdirectory(src/App/App) 
add_subdirectory(src/Utils/Math)
add_subdirectory(src/Utils/MathTest)