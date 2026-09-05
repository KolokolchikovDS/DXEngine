# ================ Engine.Runtime.Debug ================
set(TARGET_NAME Engine.Runtime.Debug)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Debug")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Runtime.Text
    Engine.Runtime.Assets
    TBB::tbb
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)
