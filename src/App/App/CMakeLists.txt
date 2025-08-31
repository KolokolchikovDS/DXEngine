# ================ APP ================
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
file(GLOB APP_CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB APP_HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
file(GLOB APP_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(APP_FILES ${APP_CPP_FILES} ${APP_HPP_FILES} ${APP_IXX_FILES})

add_executable(App ${APP_FILES})
target_include_directories(App PRIVATE  ${CMAKE_SOURCE_DIR}/src)
target_compile_features(App PRIVATE cxx_std_23)
set_target_properties(App PROPERTIES FOLDER "App/App")

# ================ LINKS ================
target_link_libraries(App PRIVATE Math)
target_link_libraries(App PRIVATE WindowApp)
target_link_libraries(App PRIVATE TBB::tbb)
target_link_libraries(App PRIVATE TBB::tbbmalloc)
target_link_libraries(App PRIVATE TBB::tbbmalloc_proxy)
target_link_libraries(App PRIVATE Logger)