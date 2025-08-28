# ================ TimerTest ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(TimerTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(TimerTest PROPERTIES FOLDER "Utils/Timer")

# ================ LINKS ================
target_link_libraries(TimerTest PRIVATE gtest_main)
target_link_libraries(TimerTest PRIVATE Timer)

target_include_directories(TimerTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)