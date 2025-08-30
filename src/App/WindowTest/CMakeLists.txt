# ================ WindowApp Test ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(WindowTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(WindowTest PROPERTIES FOLDER "App/Window")

# ================ LINKS ================
target_link_libraries(WindowTest PRIVATE gtest_main)
target_link_libraries(WindowTest PRIVATE WindowApp)

target_include_directories(WindowTest PRIVATE ${CMAKE_SOURCE_DIR}/src)