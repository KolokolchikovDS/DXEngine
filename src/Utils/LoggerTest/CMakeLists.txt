# ================ Logger Test ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(LoggerTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(LoggerTest PROPERTIES FOLDER "Utils/Logger")

# ================ LINKS ================
target_link_libraries(LoggerTest PRIVATE gtest_main)
target_link_libraries(LoggerTest PRIVATE Logger)
target_link_libraries(LoggerTest PRIVATE Math)

target_include_directories(LoggerTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)