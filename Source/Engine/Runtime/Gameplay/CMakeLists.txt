# ================ Engine.Runtime.Gameplay ================
set(TARGET_NAME Engine.Runtime.Gameplay)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Gameplay")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    TBB::tbb
    Engine.Runtime.Input
    Engine.Runtime.Assets
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)
