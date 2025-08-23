# ================ Window ================
file(GLOB WINDOW_CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB WINDOW_HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
add_library(WindowApp STATIC ${WINDOW_CPP_FILES} ${WINDOW_HPP_FILES})
set_target_properties(WindowApp PROPERTIES FOLDER "App")

# ================ LINKS ================
target_link_libraries(WindowApp PRIVATE Math)

target_include_directories(WindowApp PRIVATE ${CMAKE_SOURCE_DIR}/src)