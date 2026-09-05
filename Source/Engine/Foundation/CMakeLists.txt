# ================ Engine.Foundation  ================
set(TARGET_NAME Engine.Foundation)
engine_module_target(${TARGET_NAME} "Engine/Foundation")

# ================ LINKS ================
target_link_libraries(${TARGET_NAME} PUBLIC 
    DirectXMath
    WinPixEventRuntime
    TBB::tbb
    boost_unordered
    )

target_include_directories(${TARGET_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})