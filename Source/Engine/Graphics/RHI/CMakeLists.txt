# ================ Engine.Graphics.RHI ================
set(TARGET_NAME Engine.Graphics.RHI)
engine_module_target(${TARGET_NAME} "Engine/Graphics/RHI")

target_compile_definitions(${TARGET_NAME}  PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}  PRIVATE
    d3d12
    dxgi
    dxguid
    dxcompiler
    D3D12MemoryAllocator
    nvrhi
    nvrhi_d3d12 
    ShaderMakeBlob
    Engine.Foundation
    DirectXMath
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)