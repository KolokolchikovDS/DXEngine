# ================= PROJECT OPTIONS (TARGET-BASED) =====================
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
        /WX                # TREAT ALL WARNINGS AS ERRORS
        /volatile:iso      # strict volatile semantics
        
         # --- Conversion & Promotion Warnings ---
        /w14242            # warn: conversion, possible loss of data
        /w14365            # warn: signed/unsigned mismatch
        /w14388            # warn: signed/unsigned mismatch in comparison
        /w14287            # warn: unsigned/negative constant mismatch
        /w14254            # warn: type conversion in bit field
        /we4062            # error: enumerator in switch not handled
        /we4265            # error: class has virtual functions, but non-virtual destructor

        # --- Extra Strict Warnings ---
        /w14245            # warn: conversion from 'int' to 'const unsigned int', signed/unsigned mismatch
        /w14263            # warn: member function does not override any base class virtual member function
        /w14289            # warn: nonstandard extension used: 'for' loop control variable declared in the for-loop is used outside
        /w14296            # warn: operator has undefined behavior
        /w14311            # warn: 'variable' : pointer truncation from 'type' to 'type'
        /w14545            # warn: expression before comma evaluates to a function which is missing an argument list
        /w14546            # warn: function call before comma missing argument list
        /w14547            # warn: 'operator' : operator before comma has no effect; expected operator with side-effect
        /w14549            # warn: 'operator' : operator before comma has no effect; did you intend 'operator'?
        /w14555            # warn: expression has no effect; expected expression with side-effect
        /w14619            # warn: pragma warning: there is no warning number 'number'
        /w14640            # warn: Enable warning on thread un-safe static member initialization
        /w14826            # warn: Conversion from 'type1' to 'type_2' is sign-extended. This may cause unexpected runtime behavior.
        /w14905            # warn: wide string literal cast to 'LPSTR'
        /w14906            # warn: string literal cast to 'LPWSTR'
        /w14928            # warn: illegal copy-initialization; more than one user-defined conversion has been implicitly applied
        /w15219            # warn: implicit conversion from 'type' to 'type', possible loss of data

         # ---  EXTERNAL ---
        /external:W0           
        /external:anglebrackets 

        # ---  DISABLE ---
        /wd4324            # structure was padded due to alignment specifier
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
        /Od                # disable optimizations
        /Zi                # debug info
        /GS                # buffer security check
        /RTC1              # runtime error checks 
        /sdl               # strict security checks
        /guard:cf          # control flow guard
    >

    # RelWithDebInfo: optimized with full debug info
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:RelWithDebInfo>>:
        /O2                # optimize for speed
        /Zi                # debug info
        /GS                # buffer security check
        /Oi                # generate intrinsic functions
        /Ot                # favor fast code
        /fp:fast           # fast floating point model
        /arch:AVX2         # use AVX2 instructions
        /sdl               # strict security checks
        /guard:cf          # control flow guard
    >

    # Release: maximum performance
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:
        /O2                # optimize for speed
        /Oi                # generate intrinsic functions
        /Ot                # favor fast code
        /fp:fast           # fast floating point model
        /arch:AVX2         # use AVX2 instructions
        /Gy                # function-level linking
        /Gw                # optimize global data
        /GS-               # disable buffer security check for MAX perf
        /Ob3               # aggressive inline
        /Qpar              # auto-parallelizer for loops
    >
)

# Linker options per configuration
target_link_options(project_options INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:
        /ignore:4099       # Disable LNK4099 (missing PDB for static libraries)
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>:
        /DEBUG:FASTLINK
        /INCREMENTAL
        /GUARD:CF          # enable control flow guard in linker
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:RelWithDebInfo>>:
        /DEBUG:FULL
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:ICF
        /GUARD:CF          # enable control flow guard in linker
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:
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