# ================ CoreTypes ================
file(GLOB CORE_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
add_library(CoreTypes STATIC ${CORE_IXX_FILES})
target_compile_features(CoreTypes PRIVATE cxx_std_23)
set_target_properties(CoreTypes PROPERTIES FOLDER "Core/CoreTypes")

# ================ LINKS ================
