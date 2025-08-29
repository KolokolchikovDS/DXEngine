# ================ DelegateTest ================
file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(EventSystemTest ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})
set_target_properties(EventSystemTest PROPERTIES FOLDER "Utils/EventSystem")

# ================ LINKS ================
target_link_libraries(EventSystemTest PRIVATE gtest_main)
target_link_libraries(EventSystemTest PRIVATE EventSystem)
target_link_libraries(EventSystemTest PRIVATE Logger)

target_include_directories(EventSystemTest PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty/googletest/include)