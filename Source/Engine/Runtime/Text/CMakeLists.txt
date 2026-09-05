# ================ Engine.Runtime.Text ================
set(TARGET_NAME Engine.Runtime.Text)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Text")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Runtime.Assets
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)
