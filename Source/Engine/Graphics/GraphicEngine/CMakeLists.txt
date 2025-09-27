# ================ Engine.Graphics.GraphicsEngine ================
set(TARGET_NAME Engine.Graphics.GraphicsEngine)
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Graphics/GraphicsEngine"
)
target_compile_features(${TARGET_NAME}  PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE PROJ_FILES
    CONFIGURE_DEPENDS
    "${BASE_DIR}/*.ixx"
    "${BASE_DIR}/*.cpp"
    "${BASE_DIR}/*.hpp"
    "${BASE_DIR}/*.h"
)

target_sources(${TARGET_NAME}  PRIVATE ${PROJ_FILES})
source_group(TREE "${BASE_DIR}" FILES ${PROJ_FILES})

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} 
     PUBLIC DirectXMath)

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.RHI.DX12
    nvrhi
    nvrhi_d3d12 
    ShaderMakeBlob
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    "${CMAKE_SOURCE_DIR}/External"
)

add_dependencies(${TARGET_NAME}  Shaders)