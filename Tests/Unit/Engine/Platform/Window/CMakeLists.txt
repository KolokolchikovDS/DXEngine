# ================ Engine.Platform.Window.Test ================

set(WINDOW_TEST_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE WINDOW_TEST_FILES
    CONFIGURE_DEPENDS
    "${WINDOW_TEST_BASE_DIR}/*.test.cpp"
)

set(WINDOW_TEST_MAIN "${WINDOW_TEST_BASE_DIR}/main.cpp")

add_executable(Engine.Platform.Window.Test
    ${WINDOW_TEST_MAIN}
    ${WINDOW_TEST_FILES}
)

set_target_properties(Engine.Platform.Window.Test PROPERTIES
    FOLDER "Tests/Unit/Engine/Platform/Window"
)

source_group(TREE "${WINDOW_TEST_BASE_DIR}" FILES ${WINDOW_TEST_MAIN} ${WINDOW_TEST_FILES})

# ================ LINKS ================
target_link_libraries(Engine.Platform.Window.Test
    PRIVATE
        gtest_main
        Engine.Platform.Window
        TBB::tbb
        TBB::tbbmalloc
        TBB::tbbmalloc_proxy
)

add_test(NAME Engine.Platform.Window.Test COMMAND Engine.Platform.Window.Test)