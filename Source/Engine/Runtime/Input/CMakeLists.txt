# ================ Engine.Runtime.Input ================
set(TARGET_NAME Engine.Runtime.Input)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Input")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Platform.Window
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)
