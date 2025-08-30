# ================ Random ================
file(GLOB RAND_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
add_library(Random STATIC ${RAND_IXX_FILES})
target_compile_features(Random PRIVATE cxx_std_23)
set_target_properties(Random PROPERTIES FOLDER "Utils/Random")

# ================ LINKS ================
