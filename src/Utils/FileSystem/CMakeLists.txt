# ================ FileSystem ================
file(GLOB FILE_IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
add_library(FileSystem STATIC ${FILE_IXX_FILES})
target_compile_features(FileSystem PRIVATE cxx_std_23)
set_target_properties(FileSystem PROPERTIES FOLDER "Utils/FileSystem")

# ================ LINKS ================
