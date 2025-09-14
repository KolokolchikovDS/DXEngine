# ================ Engine.Graphics.RHI.DX12  ================
set(TARGET_NAME Engine.Graphics.RHI.DX12)
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Graphics/RHI/DX12"
)
target_compile_features(${TARGET_NAME}  PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE DX12_FILES
    CONFIGURE_DEPENDS
    "${BASE_DIR}/*.ixx"
    "${BASE_DIR}/*.cpp"
    "${BASE_DIR}/*.hpp"
    "${BASE_DIR}/*.h"
)

target_sources(${TARGET_NAME}  PRIVATE ${DX12_FILES})
source_group(TREE "${BASE_DIR}" FILES ${DX12_FILES})


# ================ Defines ================
target_compile_definitions(${TARGET_NAME}  PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} 
     PUBLIC DirectXMath)

target_link_libraries(${TARGET_NAME}  PRIVATE
    d3d12
    dxgi
    dxguid
    dxcompiler
    D3D12MemoryAllocator
    Engine.Foundation
    nvrhi
    nvrhi_d3d12 
)

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External/DirectXTK12/Inc"
    "${CMAKE_SOURCE_DIR}/External/DirectXTK12/Src"
)
