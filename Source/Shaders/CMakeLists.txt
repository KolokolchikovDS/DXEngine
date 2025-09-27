# ================ Shaders ================

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE HLSL_ALL
    CONFIGURE_DEPENDS
    "${BASE_DIR}/*.hlsl"
    "${BASE_DIR}/*.hlsli"
    "${BASE_DIR}/*.inc"
)

add_custom_target(Shaders SOURCES ${HLSL_ALL})

source_group(TREE "${BASE_DIR}" FILES ${HLSL_ALL})

set_target_properties(Shaders PROPERTIES FOLDER "Shaders")