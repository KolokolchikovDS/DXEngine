# ================ Engine.Runtime.Debug ================
set(TARGET_NAME Engine.Runtime.Debug)
add_library(${TARGET_NAME} STATIC)

set_target_properties(${TARGET_NAME}  PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Runtime/Debug"
)
target_compile_features(${TARGET_NAME}  PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

engine_target_sources(${TARGET_NAME} "${BASE_DIR}")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.Renderer
    Engine.Runtime.Text
    Engine.Runtime.Assets
    Engine.Runtime.Gameplay
    TBB::tbb
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    "${CMAKE_SOURCE_DIR}/External"
)
