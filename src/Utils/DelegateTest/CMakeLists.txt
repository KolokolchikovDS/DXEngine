# ================ DelegateTest ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(DelegateTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(DelegateTest PROPERTIES FOLDER "Utils/Delegate")

# ================ LINKS ================
target_link_libraries(DelegateTest PRIVATE gtest_main)
target_link_libraries(DelegateTest PRIVATE Delegate)

target_include_directories(DelegateTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)