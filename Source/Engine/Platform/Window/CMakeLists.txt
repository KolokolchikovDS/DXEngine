# ================ Engine.Platform.Window  ================
set(TARGET_NAME Engine.Platform.Window)
add_library(${TARGET_NAME} STATIC)

set_target_properties(Engine.Platform.Window PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Platform/Window"
)
target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

engine_target_sources(${TARGET_NAME} "${BASE_DIR}")

# ================ Resources ===================
if (WIN32)
    set(APP_RC ${CMAKE_CURRENT_LIST_DIR}/Resources/App.rc)

    target_sources(${TARGET_NAME} PRIVATE
        ${APP_RC}
        ${CMAKE_CURRENT_LIST_DIR}/Resources/resource.h
    )

    target_link_libraries(${TARGET_NAME} PRIVATE Dwmapi)
endif()

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/Source/Engine/Platform/Window/Resources"
)

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} PUBLIC Engine.Foundation)
target_link_libraries(${TARGET_NAME} PUBLIC Shcore.lib)