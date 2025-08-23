# ================ APP ================
add_executable(App ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
target_include_directories(App PRIVATE  ${CMAKE_SOURCE_DIR}/src)
target_compile_features(App PRIVATE cxx_std_23)
set_target_properties(App PROPERTIES FOLDER "App")

# ================ LINKS ================
target_link_libraries(App PRIVATE Math)
target_link_libraries(App PRIVATE WindowApp)