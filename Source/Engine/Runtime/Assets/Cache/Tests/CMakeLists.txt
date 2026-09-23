# ================ Engine.Runtime.Assets.Cache tests ================
set(TARGET_NAME Engine.Runtime.Assets.Cache.Tests)

add_executable(${TARGET_NAME}
    AssetCacheTests.cpp
)

set_target_properties(${TARGET_NAME} PROPERTIES
    LINKER_LANGUAGE CXX
    FOLDER "Tests"
)

target_compile_features(${TARGET_NAME} PRIVATE cxx_std_23)

target_link_libraries(${TARGET_NAME} PRIVATE
    Engine.Foundation
    Engine.Runtime.Assets
    TBB::tbb
    TBB::tbbmalloc
    gtest
    gtest_main
)

set_common_output_dirs(${TARGET_NAME})

add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
