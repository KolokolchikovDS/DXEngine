# ================ Engine.Foundation.Test  ================

set(TEST_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE TEST_FILES
    CONFIGURE_DEPENDS
    "${TEST_BASE_DIR}/*.test.cpp"
)

set(TEST_MAIN "${TEST_BASE_DIR}/main.cpp")

add_executable(Engine.Foundation.Test
    ${TEST_MAIN}
    ${TEST_FILES}
)

set_target_properties(Engine.Foundation.Test PROPERTIES
    FOLDER "Tests/Unit/Engine/Foundation"
)

source_group(TREE "${TEST_BASE_DIR}" FILES ${TEST_MAIN} ${TEST_FILES})

# ================ LINKS ================
target_link_libraries(Engine.Foundation.Test
    PRIVATE
        gtest_main
        Engine.Foundation
        TBB::tbb
        TBB::tbbmalloc
        TBB::tbbmalloc_proxy
)

target_include_directories(Engine.Foundation.Test PRIVATE
    "${CMAKE_SOURCE_DIR}/External/googletest/include"
)

add_test(NAME Engine.Foundation.Test COMMAND Engine.Foundation.Test)