# ================ Engine.Foundation  ================
set(TARGET_NAME Engine.Foundation)
add_library(${TARGET_NAME} STATIC)

set_target_properties(Engine.Foundation PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Engine/Foundation"
)
target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

set(BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")

engine_target_sources(${TARGET_NAME} "${BASE_DIR}")

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} PUBLIC 
    DirectXMath
    WinPixEventRuntime
    TBB::tbb
    boost_unordered
    hlslpp
    )
    
target_link_libraries(${TARGET_NAME} PRIVATE  
     nvrhi
)

target_include_directories(${TARGET_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})