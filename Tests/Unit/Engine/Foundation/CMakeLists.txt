# ================ Engine.Foundation.Test  ================
file(GLOB_RECURSE TEST_FILES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/*.test.cpp"
)

add_executable(Engine.Foundation.Test
    ${CMAKE_CURRENT_LIST_DIR}/main.cpp
    ${TEST_FILES}
)

set_target_properties(Engine.Foundation.Test PROPERTIES
    FOLDER "Tests/Unit/Engine/Foundation"
)

# ================ LINKS ================
target_link_libraries(Engine.Foundation.Test
    PRIVATE
        gtest_main
        Engine.Foundation
)

target_include_directories(Engine.Foundation.Test PRIVATE
    ${CMAKE_SOURCE_DIR}/External/googletest/include
)

add_test(NAME Engine.Foundation.Test COMMAND Engine.Foundation.Test)