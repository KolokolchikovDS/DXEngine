# ================ Engine.Runtime.Assets ================
set(TARGET_NAME Engine.Runtime.Assets)
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Runtime/Assets"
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

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.Resources
    meshoptimizer
    CDT
    TBB::tbb
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
)

# ================ ASSETS DEPLOYMENT ================
set(DESTINATION_DIR "${CMAKE_BINARY_DIR}/out/$<CONFIG>/bin/Resources")

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
        "${DESTINATION_DIR}"
    
    COMMENT "Deploying Engine Resources to binary directory."
)