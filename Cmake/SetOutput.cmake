function(set_common_output_dirs target)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "set_common_output_dirs: target '${target}' not found")
    endif()

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/$<CONFIG>/bin"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/$<CONFIG>/lib"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/$<CONFIG>/lib"
        PDB_OUTPUT_DIRECTORY     "${CMAKE_BINARY_DIR}/out/$<CONFIG>/bin"
        COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/$<CONFIG>/bin"
    )

    if(CMAKE_CONFIGURATION_TYPES)
        foreach(cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
            string(TOUPPER "${cfg}" CFGU)
            set_target_properties(${target} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY_${CFGU} "${CMAKE_BINARY_DIR}/out/${cfg}/bin"
                LIBRARY_OUTPUT_DIRECTORY_${CFGU} "${CMAKE_BINARY_DIR}/out/${cfg}/lib"
                ARCHIVE_OUTPUT_DIRECTORY_${CFGU} "${CMAKE_BINARY_DIR}/out/${cfg}/lib"
                PDB_OUTPUT_DIRECTORY_${CFGU}     "${CMAKE_BINARY_DIR}/out/${cfg}/bin"
                COMPILE_PDB_OUTPUT_DIRECTORY_${CFGU} "${CMAKE_BINARY_DIR}/out/${cfg}/bin"
            )
        endforeach()
    endif()
endfunction()