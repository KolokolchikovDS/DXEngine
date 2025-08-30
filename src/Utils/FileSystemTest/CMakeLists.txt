# ================ FileSystemTest ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(FileSystemTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(FileSystemTest PROPERTIES FOLDER "Utils/FileSystem")

# ================ LINKS ================
target_link_libraries(FileSystemTest PRIVATE gtest_main)
target_link_libraries(FileSystemTest PRIVATE FileSystem)

target_include_directories(FileSystemTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)