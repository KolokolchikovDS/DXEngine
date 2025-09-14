# ================ EXTERNAL ================

# ================ GTEST ================
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(googletest EXCLUDE_FROM_ALL)
set_target_properties(gtest PROPERTIES FOLDER "External/Gtest")
set_target_properties(gtest_main PROPERTIES FOLDER "External/Gtest")

# ================ DirectXMath ================
add_subdirectory(DirectXMath EXCLUDE_FROM_ALL)

# ================ TBB ================
option(TBB_TEST "Build TBB tests" OFF)
option(TBB_VERIFY_DEPENDENCY_SIGNATURE "Verify TBB deps signature" OFF)
add_subdirectory(oneTBB)

set(TBB_TARGETS tbb tbbmalloc tbbmalloc_proxy)
foreach(tgt IN LISTS TBB_TARGETS)
    if(TARGET ${tgt})
        set_target_properties(${tgt} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}"
            ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}"
        )
        foreach(cfg IN LISTS _cfgs)
            string(TOUPPER "${cfg}" CFGU)
            set_target_properties(${tgt} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/bin"
                LIBRARY_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib"
                ARCHIVE_OUTPUT_DIRECTORY_${CFGU} "${_out_root}/${cfg}/lib"
            )
        endforeach()
        set_target_properties(${tgt} PROPERTIES FOLDER "External/Tbb")
    endif()
endforeach()
# ================ DirectXTK12 ================
add_subdirectory(DirectXTK12)
set_target_properties(DirectXTK12 PROPERTIES FOLDER "External/DirectXTK12")

# ================ magic_enum ================
add_subdirectory(magic_enum)
set_target_properties(magic_enum PROPERTIES FOLDER "External/magic_enum")

# ================ NVRHI ================
add_subdirectory(NVRHI)
set_target_properties(nvrhi PROPERTIES FOLDER "External/Nvrhi")
set_target_properties(nvrhi_d3d11 PROPERTIES FOLDER "External/Nvrhi")
set_target_properties(nvrhi_d3d12 PROPERTIES FOLDER "External/Nvrhi")
set_target_properties(nvrhi_vk PROPERTIES FOLDER "External/Nvrhi")
set_target_properties(DirectX-Guids PROPERTIES FOLDER "External/DirectX")
set_target_properties(DirectX-Headers PROPERTIES FOLDER "External/DirectX")