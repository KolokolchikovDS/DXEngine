# ================ Editor.App ================
add_executable(Editor.App)

set_target_properties(Editor.App PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Editor/App"
)
target_compile_features(Editor.App PRIVATE cxx_std_23)

set(APP_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE APP_FILES
    CONFIGURE_DEPENDS
    "${APP_BASE_DIR}/*.ixx"
    "${APP_BASE_DIR}/*.cpp"
    "${APP_BASE_DIR}/*.hpp"
    "${APP_BASE_DIR}/*.h"
)

target_sources(Editor.App PRIVATE ${APP_FILES})

source_group(TREE "${APP_BASE_DIR}" FILES ${APP_FILES})

if (WIN32)
    set(RES_DIR ${CMAKE_SOURCE_DIR}/Source/Engine/Platform/Window/Resources)
    set(APP_RC ${RES_DIR}/App.rc)
    set(RES_HDR ${RES_DIR}/resource.h)

    target_sources(Editor.App PRIVATE
        ${APP_RC}
        ${RES_HDR}
    )

    source_group("Resources" FILES
        ${APP_RC}
        ${RES_HDR}
    )

    target_link_libraries(Editor.App PRIVATE Dwmapi)
    target_include_directories(Editor.App PRIVATE ${RES_DIR})
endif()

# ================ LINKS ================
target_link_libraries(Editor.App PRIVATE 
    Engine.Foundation
    Engine.Platform.Window 
    TBB::tbb
    TBB::tbbmalloc
    TBB::tbbmalloc_proxy
    magic_enum
    Engine.Graphics.GraphicsEngine
)