# ================ WindowApp Test ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(WindowAppTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(WindowAppTest PROPERTIES FOLDER "App")

# ================ LINKS ================
target_link_libraries(WindowAppTest PRIVATE gtest_main)
target_link_libraries(WindowAppTest PRIVATE WindowApp)

target_include_directories(WindowAppTest PRIVATE ${CMAKE_SOURCE_DIR}/src)