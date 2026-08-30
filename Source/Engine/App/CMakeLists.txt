# ================ Engine.App ================
set(TARGET_NAME Engine.App)
add_executable(${TARGET_NAME})

set_target_properties(${TARGET_NAME} PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/App"
)

target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

engine_target_sources(${TARGET_NAME} "${BASE_DIR}")

if (WIN32)
    set(RES_DIR "${CMAKE_SOURCE_DIR}/Source/Engine/Platform/Window/Resources")
    set(APP_RC "${RES_DIR}/App.rc")
    set(RES_HDR "${RES_DIR}/resource.h")

    target_sources(${TARGET_NAME}
        PRIVATE
            ${APP_RC}
            ${RES_HDR}
    )

    source_group("Resources" FILES
        ${APP_RC}
        ${RES_HDR}
    )

    target_link_libraries(${TARGET_NAME} PRIVATE Dwmapi)
    target_include_directories(${TARGET_NAME} PRIVATE "${RES_DIR}")
endif()

# ================ LINKS ================
target_link_libraries(${TARGET_NAME}
    PRIVATE
        Engine.Foundation
        Engine.Graphics.Renderer
        Engine.Graphics.RHI
        Engine.Platform.Window
        TBB::tbb
        TBB::tbbmalloc
        Engine.Runtime.Assets
        Engine.Runtime.Gameplay
        Engine.Runtime.Input
        Engine.Runtime.Text
        Engine.Runtime.Debug
)

add_dependencies(Engine.App CopyResources)