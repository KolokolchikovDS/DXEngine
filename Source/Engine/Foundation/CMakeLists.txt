# ================ Engine.Foundation  ================
add_library(Engine.Foundation STATIC)

set_target_properties(Engine.Foundation PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Foundation"
)
target_compile_features(Engine.Foundation PRIVATE cxx_std_23)

set(FOUNDATION_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB_RECURSE FOUNDATION_FILES
    CONFIGURE_DEPENDS
    "${FOUNDATION_BASE_DIR}/*.ixx"
    "${FOUNDATION_BASE_DIR}/*.cpp"
    "${FOUNDATION_BASE_DIR}/*.hpp"
    "${FOUNDATION_BASE_DIR}/*.h"
)

target_sources(Engine.Foundation PRIVATE ${FOUNDATION_FILES})

source_group(TREE "${FOUNDATION_BASE_DIR}" FILES ${FOUNDATION_FILES})

# ================ LINKS ================
target_link_libraries(Engine.Foundation PUBLIC 
    DirectXMath
    WinPixEventRuntime
    TBB::tbb
    boost_unordered
    hlslpp
    )
    
target_link_libraries(Engine.Foundation PRIVATE  
     nvrhi
)

target_include_directories(Engine.Foundation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})