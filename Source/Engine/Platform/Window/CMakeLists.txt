# ================ Engine.Platform.Window  ================

add_library(Engine.Platform.Window STATIC)

set_target_properties(Engine.Platform.Window PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Platform/Window"
)
target_compile_features(Engine.Platform.Window PRIVATE cxx_std_23)

set(WINDOW_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE WINDOW_FILES
    CONFIGURE_DEPENDS
    "${WINDOW_BASE_DIR}/*.ixx"
    "${WINDOW_BASE_DIR}/*.cpp"
    "${WINDOW_BASE_DIR}/*.hpp"
    "${WINDOW_BASE_DIR}/*.h"
)

target_sources(Engine.Platform.Window PRIVATE ${WINDOW_FILES})

source_group(TREE "${WINDOW_BASE_DIR}" FILES ${WINDOW_FILES})

# ================ Resources ===================
if (WIN32)
    set(APP_RC ${CMAKE_CURRENT_LIST_DIR}/Resources/App.rc)

    target_sources(Engine.Platform.Window PRIVATE
        ${APP_RC}
        ${CMAKE_CURRENT_LIST_DIR}/Resources/resource.h
    )

    target_link_libraries(Engine.Platform.Window PRIVATE Dwmapi)
endif()

target_include_directories(Engine.Platform.Window PRIVATE
    "${CMAKE_SOURCE_DIR}/Source/Engine/Platform/Window/Resources"
)

# ================ LINKS ================
target_link_libraries(Engine.Platform.Window PUBLIC Engine.Foundation)
target_link_libraries(Engine.Platform.Window PUBLIC Shcore.lib)