# ================ Editor.App ================
set(TARGET_NAME Editor.App)
add_executable(${TARGET_NAME})

set_target_properties(${TARGET_NAME} PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Editor/App"
)
target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

set(APP_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE APP_FILES
    CONFIGURE_DEPENDS
    "${APP_BASE_DIR}/*.ixx"
    "${APP_BASE_DIR}/*.cpp"
    "${APP_BASE_DIR}/*.hpp"
    "${APP_BASE_DIR}/*.h"
)

target_sources(${TARGET_NAME} PRIVATE ${APP_FILES})

source_group(TREE "${APP_BASE_DIR}" FILES ${APP_FILES})

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} PRIVATE 
)