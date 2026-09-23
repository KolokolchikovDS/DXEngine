# ================ Shaders ================
set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE SHADER_FILES
    CONFIGURE_DEPENDS
    "${BASE_DIR}/*.hlsl"
    "${BASE_DIR}/*.hlsli"
    "${BASE_DIR}/*.inc"
)

file(GLOB_RECURSE CONFIG_FILES
    CONFIGURE_DEPENDS
    "${BASE_DIR}/*.cfg"
)

set(SHARED_SHADER_HEADERS
    "${CMAKE_SOURCE_DIR}/Source/Shaders/Include/Environment.hlsli"
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/SharedRenderTypes.h"
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/SharedConstants.h"
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/EngineSettings.h"
)

# The RTXDI resampling shader library: dependency-tracked like the engine shaders so that a bump of
# the vendored SDK rebuilds everything that includes it.
file(GLOB_RECURSE RTXDI_SHADER_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/External/RTXDI/Include/Rtxdi/*.hlsli"
    "${CMAKE_SOURCE_DIR}/External/RTXDI/Include/Rtxdi/*.h"
)

# The RTXGI (DDGI) shader library, tracked the same way: a bump of the vendored SDK rebuilds the
# shaders that include it.
file(GLOB_RECURSE RTXGI_SHADER_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/shaders/*.hlsl"
    "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/include/rtxgi/*.h"
    "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/include/rtxgi/ddgi/*.h"
)

add_library(Shaders OBJECT
    ${SHADER_FILES}
    ${CONFIG_FILES}
)

set_target_properties(Shaders PROPERTIES 
    FOLDER "Shaders"
    LINKER_LANGUAGE CXX
)


target_include_directories(Shaders PRIVATE
    "${BASE_DIR}"
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared"
)

set_source_files_properties(${SHADER_FILES}
    PROPERTIES
        HEADER_FILE_ONLY TRUE   
        VS_TOOL_OVERRIDE "None" 
)

target_link_libraries(Shaders  PRIVATE
    Engine.Foundation
) 

target_sources(Shaders PRIVATE 
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/SharedRenderTypes.h"
)

# ================ Shaders Compile ================
include(CompileShaders.cmake)

set(SHADERS_OUT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")

compile_shaders_dx12(
    TARGET Shaders_Compile
    SHADERMAKE_TARGET ShaderMake   
    DXC_TARGET        DXC          
    CONFIGS ${CONFIG_FILES}
    OUT_DIR "${SHADERS_OUT}"
    SOURCES ${SHADER_FILES} ${SHARED_SHADER_HEADERS} ${RTXDI_SHADER_HEADERS} ${RTXGI_SHADER_HEADERS}
    INCLUDES "${BASE_DIR}" "${BASE_DIR}/RtxdiBridge" "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared" "${CMAKE_SOURCE_DIR}/External/XeGTAO" "${CMAKE_SOURCE_DIR}/External/RTXDI/Include" "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/shaders" "${CMAKE_SOURCE_DIR}/External/RTXGI/rtxgi-sdk/include"
    IGNORE_INCLUDES "Math/Vector.h" "Math/Matrix.h" "cstdint" "cstddef" "stdint.h" "stddef.h" "cmath" "vaShared.hlsl" "DDGIShaderConfig.h" "d3d12.h" "vulkan/vulkan.h"
    SHADER_MODEL 6_6
    OUTPUT_EXT ".dxil"
    OPTIONS "--project=DXEngine --verbose --allResourcesBound --hlsl2021 -X -enable-16bit-types"
    OPTIONS_DEBUG  "-O 0 --PDB --embedPDB"
    OPTIONS_RELEASE "-O 3 --stripReflection"
    OPTIONS_RELWITHDEBINFO "-O 3 --PDB --embedPDB"
)

add_dependencies(Shaders Shaders_Compile)
set_target_properties(Shaders_Compile PROPERTIES FOLDER "Internal")