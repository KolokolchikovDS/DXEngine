# ================ Engine.Graphics.Renderer ================
set(TARGET_NAME Engine.Graphics.Renderer)
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Graphics/Renderer"
)
target_compile_features(${TARGET_NAME}  PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

engine_target_sources(${TARGET_NAME} "${BASE_DIR}")

target_compile_definitions(${TARGET_NAME}  PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.RHI
    nvrhi
    TBB::tbb 
    DirectXTex
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    "${CMAKE_SOURCE_DIR}/External"
)

add_dependencies(${TARGET_NAME}  Shaders)