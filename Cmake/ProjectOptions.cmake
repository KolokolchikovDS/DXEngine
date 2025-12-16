# ================= PROJECT OPTIONS (TARGET-BASED) =====================
# This file defines two INTERFACE targets with compile/link options and
# helper functions to:
#  - collect targets created under a directory tree
#  - apply the options to those targets correctly (based on target type)
#
# Usage example (in Source/CMakeLists.txt):
#   add_subdirectory(Engine)
#   add_subdirectory(Editor/App)
#   include(${CMAKE_SOURCE_DIR}/Cmake/ProjectOptions.cmake)
#   engine_collect_targets_recursive(ENGINE_TARGETS "${CMAKE_CURRENT_BINARY_DIR}")
#   engine_apply_options_to_targets(${ENGINE_TARGETS})
#
# Note:
#   - We do NOT set global CMAKE_* flags here, because this file is often
#     included after targets are created. We instead set per-target properties
#     when applying options (CRT, IPO/LTO).
#   - This avoids impacting external dependencies and keeps control localized.


# 0) INTERFACE targets carrying compile/link options to be applied per-target
add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4                # high warning level
        /permissive-       # strict C++ conformance
        /EHsc              # C++ exceptions, no SEH
        /Zc:__cplusplus    # correct __cplusplus value
        /Zc:preprocessor   # conforming preprocessor
        /Zc:inline         # remove unreferenced inline functions
        /Zc:throwingNew    # operator new throws on OOM
        /MP                # parallel compilation
        /WX-               # do not treat warnings as errors globally
    >
)

add_library(project_options INTERFACE)

if(MSVC)
    add_compile_options(/FS)
endif()

# Compiler options per configuration
target_compile_options(project_options INTERFACE
    # Debug: no optimizations, max checks
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>:
        /Od
        /RTC1
        /Zi
    >

    # RelWithDebInfo: optimized with full debug info
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:RelWithDebInfo>>:
        /O2
        /Zi
        /GS
        /Oi
        /Ot
        /fp:fast
        /arch:AVX2
    >

    # Release: maximum performance
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:
        /O2
        /GS
        /Oi
        /Ot
        /fp:fast
        /arch:AVX2
    >

    # MinSizeRel: prioritize size
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:MinSizeRel>>:
        /O1
        /GS
        /Os
    >
)

# Linker options per configuration
target_link_options(project_options INTERFACE
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>:
        /DEBUG:FASTLINK
        /INCREMENTAL
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:RelWithDebInfo>>:
        /DEBUG:FULL
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:ICF
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:ICF
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:MinSizeRel>>:
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:ICF
    >
)

# Preprocessor definitions per configuration
target_compile_definitions(project_options INTERFACE
    $<$<CONFIG:Debug>:DEBUG;_DEBUG;ENGINE_CONFIG_DEBUG>
    $<$<CONFIG:Release>:NDEBUG;ENGINE_CONFIG_RELEASE>
    $<$<CONFIG:RelWithDebInfo>:NDEBUG;ENGINE_CONFIG_RELWITHDEBINFO>
    $<$<CONFIG:MinSizeRel>:NDEBUG;ENGINE_CONFIG_MINSIZEREL>
)

# ============================== HELPERS ===============================

# Recursively collect all CMake targets created under a given binary directory.
# outVar - variable name to store the resulting list
# dir    - binary directory to scan (use ${CMAKE_CURRENT_BINARY_DIR})
function(engine_collect_targets_recursive outVar dir)
    # Targets in current directory
    get_property(_local DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    set(_acc "${_local}")

    # Recurse into subdirectories
    get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(sd IN LISTS _subs)
        engine_collect_targets_recursive(_child "${sd}")
        list(APPEND _acc ${_child})
    endforeach()

    list(REMOVE_DUPLICATES _acc)
    set(${outVar} "${_acc}" PARENT_SCOPE)
endfunction()

# Apply project_warnings + project_options to a list of targets.
# - Skips imported, utility targets, and our own interface helper targets.
# - Expands ALIAS targets to the real target.
# - For INTERFACE libraries, uses INTERFACE keyword; for others, uses PRIVATE.
# - Also sets per-target MSVC runtime and enables IPO/LTO for Release/RWDI.
function(engine_apply_options_to_targets)
    foreach(_tgt IN LISTS ARGN)
        if(NOT TARGET ${_tgt})
            message(WARNING "engine_apply_options_to_targets: target '${_tgt}' not found")
            continue()
        endif()

        # Resolve alias to real target if needed
        get_target_property(_aliased ${_tgt} ALIASED_TARGET)
        if(_aliased)
            set(_real "${_aliased}")
        else()
            set(_real "${_tgt}")
        endif()

        # Skip imported and utility targets
        get_target_property(_is_imported ${_real} IMPORTED)
        if(_is_imported)
            continue()
        endif()

        get_target_property(_type ${_real} TYPE)
        if(NOT _type OR _type STREQUAL "UTILITY")
            continue()
        endif()

        # Skip our own helper interface targets
        if(_real STREQUAL "project_warnings" OR _real STREQUAL "project_options")
            continue()
        endif()

        # Apply interface options using the correct scope
        if(_type STREQUAL "INTERFACE_LIBRARY")
            target_link_libraries(${_real} INTERFACE project_warnings project_options)
        else()
            target_link_libraries(${_real} PRIVATE project_warnings project_options)

            # Set per-target MSVC runtime (equivalent to CMAKE_MSVC_RUNTIME_LIBRARY)
            set_property(TARGET ${_real} PROPERTY
                MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

            # Enable per-target IPO/LTO for performance configurations
            set_property(TARGET ${_real} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
            set_property(TARGET ${_real} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
        endif()
    endforeach()
endfunction()