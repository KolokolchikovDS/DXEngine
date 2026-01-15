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

add_custom_target(Shaders SOURCES
    ${SHADER_FILES}
    ${CONFIG_FILES}
)
source_group(TREE "${BASE_DIR}" FILES
    ${SHADER_FILES}
    ${CONFIG_FILES}
)
set_target_properties(Shaders PROPERTIES FOLDER "Shaders")

set_source_files_properties(${SHADER_FILES}
    PROPERTIES
        HEADER_FILE_ONLY TRUE
        VS_TOOL_OVERRIDE "None" 
        VS_SHADER_INCLUDE_DIRECTORIES "${BASE_DIR}"
)

target_sources(Shaders PRIVATE ${SHADER_FILES})

# ================ Shaders Compile ================
include(CompileShaders.cmake)

set(SHADERS_OUT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")

compile_shaders_dx12(
    TARGET Shaders_Compile
    SHADERMAKE_TARGET ShaderMake   
    DXC_TARGET        DXC          
    CONFIGS ${CONFIG_FILES}
    OUT_DIR "${SHADERS_OUT}"
    SOURCES ${SHADER_FILES}
    INCLUDES ${CMAKE_SOURCE_DIR}/Shaders ${CMAKE_SOURCE_DIR}/Shaders/include
    SHADER_MODEL 6_6
    OUTPUT_EXT ".dxil"
    OPTIONS "--project=DXEngine --verbose"
    OPTIONS_DEBUG  "-O 0 --PDB --embedPDB"
    OPTIONS_RELEASE "-O 3 --stripReflection"
    OPTIONS_RELWITHDEBINFO "-O 3 --PDB --embedPDB"
)

add_dependencies(Shaders Shaders_Compile)
set_target_properties(Shaders_Compile PROPERTIES FOLDER "Shaders")