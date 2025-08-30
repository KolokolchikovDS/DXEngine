# ================ Random Test ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(RandomTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(RandomTest PROPERTIES FOLDER "Utils/Random")

# ================ LINKS ================
target_link_libraries(RandomTest PRIVATE gtest_main)
target_link_libraries(RandomTest PRIVATE Random)

target_include_directories(RandomTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)