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
        set_common_output_dirs(${tgt})
        set_target_properties(${tgt} PROPERTIES FOLDER "External/Tbb")
    endif()
endforeach()

# ================ magic_enum ================
add_subdirectory(magic_enum)
set_target_properties(magic_enum PROPERTIES FOLDER "External/magic_enum")


# ================ D3D12MemoryAllocator ================
add_subdirectory(D3D12MemoryAllocator)
set_target_properties(D3D12MemoryAllocator PROPERTIES FOLDER "External/D3D12MemoryAllocator")

# ================ NVRHI ================
set(NVRHI_WITH_D3D12MA OFF CACHE BOOL "" FORCE)
add_subdirectory(NVRHI)

foreach(tgt IN ITEMS
    nvrhi
    nvrhi_d3d11
    nvrhi_d3d12
    nvrhi_vk
    DirectX-Guids
    DirectX-Headers
)
    if (TARGET ${tgt})
        if (${tgt} STREQUAL "DirectX-Guids" OR ${tgt} STREQUAL "DirectX-Headers")
            set_target_properties(${tgt} PROPERTIES FOLDER "External/DirectX")
        else()
            set_target_properties(${tgt} PROPERTIES FOLDER "External/Nvrhi")
        endif()
    endif()
endforeach()

set(NVRHI_TARGETS
    nvrhi
    nvrhi_d3d11
    nvrhi_d3d12
    nvrhi_vk
)
foreach(tgt IN LISTS NVRHI_TARGETS)
    if (TARGET ${tgt})
        set_common_output_dirs(${tgt})
    endif()
endforeach()

# ================ SHADER MAKE ================
add_subdirectory(ShaderMake)
set_target_properties(ShaderMake PROPERTIES FOLDER "External/ShaderMake")
set_target_properties(ShaderMakeBlob PROPERTIES FOLDER "External/ShaderMake")

# ================ BOOST ================
set(BOOST_INCLUDE_LIBRARIES unordered)
add_subdirectory(Boost EXCLUDE_FROM_ALL)

set_target_properties(boost_unordered PROPERTIES FOLDER "External/Boost/unordered")

# ================ DirectXShaderCompiler ================
set(DXC_DIR "${CMAKE_SOURCE_DIR}/External/DXC/bin/x64")

if(NOT EXISTS "${DXC_DIR}/dxc.exe")
    message(FATAL_ERROR "DXC not found at: ${DXC_DIR}/dxc.exe")
endif()

add_executable(DXC IMPORTED GLOBAL)

set_target_properties(DXC PROPERTIES
    IMPORTED_LOCATION "${DXC_DIR}/dxc.exe"
    IMPORTED_LOCATION_DEBUG "${DXC_DIR}/dxc.exe"
    IMPORTED_LOCATION_RELEASE "${DXC_DIR}/dxc.exe"
    IMPORTED_LOCATION_RELWITHDEBINFO "${DXC_DIR}/dxc.exe"
    IMPORTED_LOCATION_MINSIZEREL "${DXC_DIR}/dxc.exe"
    FOLDER "External/DXC"
)

# ================ meshoptimizer ================
add_subdirectory(meshoptimizer)
set_target_properties(meshoptimizer PROPERTIES FOLDER "External/Meshoptimizer")

# ================ CDT ================
set(CDT_USE_AS_COMPILED_LIBRARY ON)
add_subdirectory(CDT)
set_target_properties(CDT PROPERTIES FOLDER "External/CDT")

# ================ MikkTSpace ================
add_subdirectory(mikktspace)
set_target_properties(mikktspace PROPERTIES FOLDER "External/MikktSpace")

# ================ fastgltf ================
set(FASTGLTF_COMPILE_AS_CPP20 YES)
set(FASTGLTF_ENABLE_CPP_MODULES NO)
set(FASTGLTF_ENABLE_TESTS NO)
set(FASTGLTF_ENABLE_EXAMPLES NO)
set(FASTGLTF_ENABLE_DOCS NO)
set(FASTGLTF_ENABLE_GLTF_RS NO)
set(FASTGLTF_ENABLE_DEPRECATED_EXT YES)
add_subdirectory(fastgltf)
set_target_properties(fastgltf PROPERTIES FOLDER "External/FastGLTF")

# ================ PIX ================
set(PIX_DIR "${CMAKE_SOURCE_DIR}/External/PIX")

if(NOT EXISTS "${PIX_DIR}/Bin/x64/WinPixEventRuntime.lib")
    message(FATAL_ERROR "PIX not found at: ${PIX_DIR}")
endif()

add_library(WinPixEventRuntime SHARED IMPORTED GLOBAL)

set_target_properties(WinPixEventRuntime PROPERTIES
    IMPORTED_IMPLIB "${PIX_DIR}/Bin/x64/WinPixEventRuntime.lib"
    IMPORTED_LOCATION "${PIX_DIR}/Bin/x64/WinPixEventRuntime.dll"
)

target_include_directories(WinPixEventRuntime SYSTEM INTERFACE "${PIX_DIR}/Include/WinPixEventRuntime")


# ================ Streamline (DLSS) ================
set(STREAMLINE_DIR "${CMAKE_SOURCE_DIR}/External/Streamline")

if(NOT EXISTS "${STREAMLINE_DIR}/lib/x64/sl.interposer.lib")
    message(FATAL_ERROR "Streamline not found at: ${STREAMLINE_DIR}")
endif()

add_library(Streamline SHARED IMPORTED GLOBAL)

set_target_properties(Streamline PROPERTIES
    IMPORTED_IMPLIB "${STREAMLINE_DIR}/lib/x64/sl.interposer.lib"
    IMPORTED_LOCATION "${STREAMLINE_DIR}/bin/x64/sl.interposer.dll"
    FOLDER "External/Streamline"
)

target_include_directories(Streamline SYSTEM INTERFACE "${STREAMLINE_DIR}/include")


# ================ HLSL++ ================
add_library(hlslpp INTERFACE)

target_include_directories(hlslpp INTERFACE 
    "${CMAKE_CURRENT_SOURCE_DIR}/hlslpp/include"
)

set_target_properties(hlslpp PROPERTIES FOLDER "External/hlslpp")

# ================ XeGTAO ================
add_subdirectory(XeGTAO)

# ================ RTXDI ================
# The resampling library builds the host-side contexts (`rtxdi::Context` and the per-algorithm
# contexts); the application bridge, the docs and the sample reference sources sit next to it unused
# - the bridge we compile lives with our shaders.
add_subdirectory(RTXDI)
set_target_properties(Rtxdi PROPERTIES FOLDER "External/RTXDI")

# NOTE: External/FidelityFX-SDK is vendored files-only (no library target);
# wire per-effect targets on demand (see its README.md).

# ================ DirectXTex ================
set(BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_SAMPLE OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BC_USE_OPENMP ON CACHE BOOL "" FORCE)
add_subdirectory(DirectXTex)
set_target_properties(DirectXTex PROPERTIES FOLDER "External/DirectXTex")
# keep OpenMP local to DirectXTex so the /openmp flag does not leak into C++20 module consumers (C5050)
target_compile_options(DirectXTex PRIVATE /openmp)
set_target_properties(DirectXTex PROPERTIES
    INTERFACE_COMPILE_OPTIONS ""
    INTERFACE_LINK_LIBRARIES "")