# ================ Asset cook fingerprint ================
# Writes a generated header holding the fingerprint of every cook-relevant translation unit. It runs as a
# build step (not at configure time) so the value always matches the sources the build compiled: editing
# any of them invalidates the cooked assets without anyone having to remember a version bump.
#
# Usage: cmake -DOUT=<header> -DSOURCES=<list> -P GenerateCookHash.cmake

if(NOT DEFINED OUT OR NOT DEFINED SOURCES)
    message(FATAL_ERROR "GenerateCookHash.cmake needs OUT and SOURCES")
endif()

set(combined "")
foreach(source IN LISTS SOURCES)
    if(NOT EXISTS "${source}")
        message(FATAL_ERROR "GenerateCookHash.cmake: missing source ${source}")
    endif()
    file(SHA256 "${source}" sourceHash)
    string(APPEND combined "${sourceHash}")
endforeach()

string(SHA256 fingerprint "${combined}")
string(SUBSTRING "${fingerprint}" 0 16 fingerprint)

file(WRITE "${OUT}.tmp" "#pragma once\n\n#define ASSET_COOK_SOURCE_HASH 0x${fingerprint}ull\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OUT}.tmp" "${OUT}")
file(REMOVE "${OUT}.tmp")
