function(engine_target_sources TARGET_NAME BASE_DIR)
    get_target_property(_type ${TARGET_NAME} TYPE)
    
    if (_type STREQUAL "INTERFACE_LIBRARY")
        set(_scope INTERFACE)
        set(_src_scope INTERFACE)
    else()
        set(_scope PUBLIC)
        set(_src_scope PRIVATE)
    endif()

    file(GLOB_RECURSE MODULE_FILES
        CONFIGURE_DEPENDS
        "${BASE_DIR}/*.ixx"
    )

    file(GLOB_RECURSE SOURCE_FILES
        CONFIGURE_DEPENDS
        "${BASE_DIR}/*.cpp"
        "${BASE_DIR}/*.hpp"
        "${BASE_DIR}/*.h"
    )

    # Tests live next to the code they cover but belong to their own target: they include googletest and
    # must never be compiled into a library.
    list(FILTER MODULE_FILES EXCLUDE REGEX "[/\\\\]Tests[/\\\\]")
    list(FILTER SOURCE_FILES EXCLUDE REGEX "[/\\\\]Tests[/\\\\]")

    target_sources(${TARGET_NAME}
        ${_src_scope}
            ${SOURCE_FILES}
    )

    if (MODULE_FILES)
        string(TOLOWER "${TARGET_NAME}_modules" FILE_SET_NAME)
        string(REPLACE "." "_" FILE_SET_NAME "${FILE_SET_NAME}")
        string(REPLACE "-" "_" FILE_SET_NAME "${FILE_SET_NAME}")

        target_sources(${TARGET_NAME}
            ${_scope}
                FILE_SET ${FILE_SET_NAME}
                TYPE CXX_MODULES
                BASE_DIRS
                    "${BASE_DIR}"
                FILES
                    ${MODULE_FILES}
        )
    endif()

    source_group(TREE "${BASE_DIR}" FILES
        ${MODULE_FILES}
        ${SOURCE_FILES}
    )
endfunction()

# Create a standard static-library engine module target.
# Sets TARGET_NAME in the caller's scope for use by subsequent commands.
function(engine_module_target TARGET_NAME FOLDER)
    add_library(${TARGET_NAME} STATIC)

    set_target_properties(${TARGET_NAME} PROPERTIES
        LINKER_LANGUAGE CXX
        FOLDER "${FOLDER}"
    )
    target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

    engine_target_sources(${TARGET_NAME} "${CMAKE_CURRENT_LIST_DIR}")

    set(TARGET_NAME ${TARGET_NAME} PARENT_SCOPE)
endfunction()