
# ================ Math Test ================
file(GLOB_RECURSE TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(MathTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(MathTest PROPERTIES FOLDER "Math")

# ================ LINKS ================
target_include_directories(MathTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)
target_link_libraries(MathTest PRIVATE gtest_main)
target_link_libraries(MathTest PRIVATE Math)