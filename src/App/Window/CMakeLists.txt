# ================ WindowApp ================
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
file(GLOB WINDOW_CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB WINDOW_HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
file(GLOB WINDOW_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
add_library(WindowApp STATIC ${WINDOW_CPP_FILES} ${WINDOW_HPP_FILES} ${WINDOW_IXX_FILES})
set_target_properties(WindowApp PROPERTIES FOLDER "App/Window")
target_compile_features(WindowApp PRIVATE cxx_std_23)

# ================ LINKS ================
target_link_libraries(WindowApp PRIVATE Math)
target_link_libraries(WindowApp PRIVATE Logger)

target_include_directories(WindowApp PRIVATE ${CMAKE_SOURCE_DIR}/src)