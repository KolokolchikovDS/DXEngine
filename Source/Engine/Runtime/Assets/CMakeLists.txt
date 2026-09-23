# ================ Engine.Runtime.Assets ================
set(TARGET_NAME Engine.Runtime.Assets)
engine_module_target(${TARGET_NAME} "Engine/Runtime/Assets")

# ================ LINKS ================

target_link_libraries(${TARGET_NAME}  PRIVATE
    Engine.Foundation
    Engine.Graphics.Renderer
    meshoptimizer
    mikktspace
    CDT
    TBB::tbb
    fastgltf 
    DirectXTex
) 

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/External"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

# ================ COOK FINGERPRINT ================
# Translation units that decide what the asset cook produces. The generated header holds their combined
# hash; it is produced by a build step, so editing any of them changes the fingerprint and invalidates
# the cooked containers on the next build - no manual version bump.
set(ASSET_COOK_SOURCES
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/EngineSettings.h"
    "${CMAKE_SOURCE_DIR}/Source/Engine/Foundation/Shared/SharedConstants.h"
    "${CMAKE_CURRENT_LIST_DIR}/Common/MeshletBuilder.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/GLTF/GLTFImporter.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/GLTF/GLTFImporter.ixx"
    "${CMAKE_CURRENT_LIST_DIR}/Texture/TextureDecoder.ixx"
)

set(ASSET_COOK_HEADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(ASSET_COOK_HEADER "${ASSET_COOK_HEADER_DIR}/AssetCookHash.h")

file(MAKE_DIRECTORY "${ASSET_COOK_HEADER_DIR}")

add_custom_command(
    OUTPUT "${ASSET_COOK_HEADER}"
    COMMAND ${CMAKE_COMMAND}
        "-DOUT=${ASSET_COOK_HEADER}"
        "-DSOURCES=${ASSET_COOK_SOURCES}"
        -P "${CMAKE_SOURCE_DIR}/CMake/GenerateCookHash.cmake"
    DEPENDS ${ASSET_COOK_SOURCES} "${CMAKE_SOURCE_DIR}/CMake/GenerateCookHash.cmake"
    COMMENT "Computing the asset cook fingerprint"
    VERBATIM
)

add_custom_target(AssetCookFingerprint DEPENDS "${ASSET_COOK_HEADER}")
set_target_properties(AssetCookFingerprint PROPERTIES FOLDER "Internal")
add_dependencies(${TARGET_NAME} AssetCookFingerprint)

# ================ TESTS ================
add_subdirectory(Cache/Tests)
