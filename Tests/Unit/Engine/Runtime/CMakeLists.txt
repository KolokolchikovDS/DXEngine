# ================ Engine.Runtime.Test  ================

set(TEST_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE TEST_FILES
    CONFIGURE_DEPENDS
    "${TEST_BASE_DIR}/*.test.cpp"
)

set(TEST_MAIN "${TEST_BASE_DIR}/main.cpp")

set(TARGET_NAME Engine.Runtime.Test)

add_executable(${TARGET_NAME}
    ${TEST_MAIN}
    ${TEST_FILES}
)

set_target_properties(${TARGET_NAME} PROPERTIES
    FOLDER "Tests/Unit/Engine/Runtime"
)

source_group(TREE "${TEST_BASE_DIR}" FILES ${TEST_MAIN} ${TEST_FILES})

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}
    PRIVATE
        gtest_main
        Engine.Foundation
        Engine.Runtime.Scene
        TBB::tbb
        TBB::tbbmalloc
        TBB::tbbmalloc_proxy
)

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External/googletest/include"
)

add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})