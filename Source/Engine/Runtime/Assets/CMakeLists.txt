# ================ Engine.Runtime.Assets ================
set(TARGET_NAME Engine.Runtime.Assets)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Assets")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.Renderer
    meshoptimizer
    mikktspace
    CDT
    TBB::tbb
    fastgltf 
    DirectXTex
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)
