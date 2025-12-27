# ================ Engine.Graphics.Engine ================
set(TARGET_NAME Engine.Graphics.Engine )
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Graphics/Engine"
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

target_compile_definitions(${TARGET_NAME}  PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    nvrhi
    Engine.Runtime.Gameplay
    Engine.Graphics.RHI
    Engine.Graphics.Frontend
    Engine.Graphics.Backend
    Engine.Graphics.Core
    Engine.Graphics.Resources
    Engine.Graphics.Utils
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    "${CMAKE_SOURCE_DIR}/External"
)

add_dependencies(${TARGET_NAME}  Shaders)