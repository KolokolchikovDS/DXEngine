function(compile_shaders_dx12)
    set(options)
    set(oneValueArgs
        TARGET OUT_DIR CONFIG SHADER_MODEL OUTPUT_EXT
        OPTIONS OPTIONS_DEBUG OPTIONS_RELEASE 
        OPTIONS_RELWITHDEBINFO  
        SHADERMAKE_TARGET DXC_TARGET DXC_PATH
    )
    set(multiValueArgs CONFIGS SOURCES INCLUDES IGNORE_INCLUDES)
    cmake_parse_arguments(SM "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT SM_TARGET)
        message(FATAL_ERROR "compile_shaders_dx12: TARGET is required")
    endif()
    if(NOT SM_OUT_DIR)
        message(FATAL_ERROR "compile_shaders_dx12: OUT_DIR is required")
    endif()
    if(NOT SM_CONFIG AND NOT SM_CONFIGS)
        message(FATAL_ERROR "compile_shaders_dx12: CONFIG or CONFIGS is required")
    endif()


    if(NOT SM_SHADER_MODEL)
        set(SM_SHADER_MODEL "6_6")
    endif()
    if(NOT SM_OUTPUT_EXT)
        set(SM_OUTPUT_EXT ".dxil")
    endif()
    if(NOT SM_SHADERMAKE_TARGET)
        set(SM_SHADERMAKE_TARGET "ShaderMake")
    endif()
    
    set(SM_SHADERMAKE_EXE "$<TARGET_FILE:${SM_SHADERMAKE_TARGET}>")

    set(tool_deps ${SM_SHADERMAKE_TARGET})
    if(SM_DXC_PATH)
        set(SM_DXC_EXE "${SM_DXC_PATH}")
    elseif(SM_DXC_TARGET)
        set(SM_DXC_EXE "$<TARGET_FILE:${SM_DXC_TARGET}>")
        list(APPEND tool_deps ${SM_DXC_TARGET})
    else()
        message(FATAL_ERROR "compile_shaders_dx12: DXC compiler is not set.")
    endif()

    set(SM_CONFIG_LIST "")
    if(SM_CONFIGS)
        list(APPEND SM_CONFIG_LIST ${SM_CONFIGS})
    endif()
    if(SM_CONFIG)
        list(APPEND SM_CONFIG_LIST ${SM_CONFIG})
    endif()

    set(include_args "")
    foreach(dir IN LISTS SM_INCLUDES)
        list(APPEND include_args -I "${dir}")
    endforeach()

    set(ignore_args "")
    foreach(path IN LISTS SM_IGNORE_INCLUDES)
        list(APPEND ignore_args --relaxedInclude "${path}")
    endforeach()

    set(opts_common "")
    set(opts_dbg   "")
    set(opts_rel   "")
    set(opts_rwdi  "") 

    if(SM_OPTIONS)
        separate_arguments(opts_common NATIVE_COMMAND "${SM_OPTIONS}")
    endif()
    if(SM_OPTIONS_DEBUG)
        separate_arguments(opts_dbg NATIVE_COMMAND "${SM_OPTIONS_DEBUG}")
    endif()
    if(SM_OPTIONS_RELEASE)
        separate_arguments(opts_rel NATIVE_COMMAND "${SM_OPTIONS_RELEASE}")
    endif()
    if(SM_OPTIONS_RELWITHDEBINFO)
        separate_arguments(opts_rwdi NATIVE_COMMAND "${SM_OPTIONS_RELWITHDEBINFO}")
    endif()

    set(opts_dbg_gen "")
    foreach(a IN LISTS opts_dbg)
        list(APPEND opts_dbg_gen "$<$<CONFIG:Debug>:${a}>")
    endforeach()

    set(opts_rwdi_gen "")
    foreach(a IN LISTS opts_rwdi)
        list(APPEND opts_rwdi_gen "$<$<CONFIG:RelWithDebInfo>:${a}>")
    endforeach()

    set(opts_rel_gen "")
    foreach(a IN LISTS opts_rel)
        list(APPEND opts_rel_gen "$<$<AND:$<NOT:$<CONFIG:Debug>>,$<NOT:$<CONFIG:RelWithDebInfo>>>:${a}>")
    endforeach()


    add_custom_command(
        OUTPUT  "${SM_OUT_DIR}/.sm_prepare"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SM_OUT_DIR}"
        COMMAND ${CMAKE_COMMAND} -E touch "${SM_OUT_DIR}/.sm_prepare"
        COMMENT "Preparing shader output dir: ${SM_OUT_DIR}"
        VERBATIM
    )

    set(stamps "")
    foreach(cfg IN LISTS SM_CONFIG_LIST)
        if(NOT EXISTS "${cfg}")
            message(FATAL_ERROR "compile_shaders_dx12: config not found: ${cfg}")
        endif()

        get_filename_component(cfg_name "${cfg}" NAME_WE)
        set(stamp "${SM_OUT_DIR}/.sm_${cfg_name}.stamp")

        set(SM_COMMAND
            "${SM_SHADERMAKE_EXE}"
                --config "${cfg}"
                --out    "${SM_OUT_DIR}"
                --platform DXIL
                --binaryBlob
                --outputExt "${SM_OUTPUT_EXT}"
                -D TARGET_D3D12
                --compiler "${SM_DXC_EXE}"
                --shaderModel ${SM_SHADER_MODEL}
                ${include_args}
                ${ignore_args}
                ${opts_common}
                ${opts_dbg_gen}
                ${opts_rel_gen}
                ${opts_rwdi_gen} 
        )

        add_custom_command(
            OUTPUT  "${stamp}"
            DEPENDS "${cfg}" "${SM_OUT_DIR}/.sm_prepare" ${SM_SOURCES} ${tool_deps}
            COMMAND ${SM_COMMAND}
            COMMAND ${CMAKE_COMMAND} -E touch "${stamp}"
            COMMENT "ShaderMake DXIL: ${cfg} -> ${SM_OUT_DIR}"
            VERBATIM
        )

        list(APPEND stamps "${stamp}")
    endforeach()

    if(TARGET ${SM_TARGET})
        add_custom_target(${SM_TARGET}_build DEPENDS ${stamps})
        add_dependencies(${SM_TARGET} ${SM_TARGET}_build ${tool_deps})
    else()
        add_custom_target(${SM_TARGET} DEPENDS ${stamps})
        add_dependencies(${SM_TARGET} ${tool_deps})
    endif()
endfunction()