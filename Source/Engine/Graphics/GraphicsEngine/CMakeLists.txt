# ================ Engine.Graphics.Renderer ================
set(TARGET_NAME Engine.Graphics.Renderer)
engine_module_target(${TARGET_NAME} "Engine/Graphics/Renderer")

target_compile_definitions(${TARGET_NAME}  PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.RHI
    nvrhi
    Rtxdi
    Streamline
    TBB::tbb
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    # The RTXGI (DDGI) headers of the vendored SDK: its own include root, the way its shaders include it.
    "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/include"
)

add_dependencies(${TARGET_NAME}  Shaders)