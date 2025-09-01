# ================ Engine.Platform.Window.Test ================

file(GLOB TEST_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
add_executable(Engine.Platform.Window.Test ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_FILES})

set_target_properties(Engine.Platform.Window.Test  PROPERTIES
    FOLDER "Tests/Unit/Engine/Platform/Window"
)
# ================ LINKS ================
target_link_libraries(Engine.Platform.Window.Test PRIVATE gtest_main)
target_link_libraries(Engine.Platform.Window.Test PRIVATE Engine.Platform.Window)


add_test(NAME Engine.Platform.Window.Test COMMAND Engine.Platform.Window.Test)