# ================ Math ================
file(GLOB MATH_CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB MATH_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(MATH_FILES ${MATH_CPP_FILES} ${MATH_IXX_FILES})
add_library(Math STATIC ${MATH_FILES})
target_compile_features(Math PRIVATE cxx_std_23)
set_target_properties(Math PROPERTIES FOLDER "Utils/Math")

# ================ LINKS ================
target_link_libraries(Math PUBLIC DirectXMath)
target_link_libraries(Math PUBLIC Random)