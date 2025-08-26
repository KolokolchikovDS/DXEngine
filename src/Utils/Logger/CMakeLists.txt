# ================ Logger ================
file(GLOB CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
file(GLOB IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(LOG_FILES ${CPP_FILES} ${HPP_FILES} ${IXX_FILES})

add_library(Logger STATIC ${LOG_FILES})

set_target_properties(Logger PROPERTIES FOLDER "Utils/Logger")
set_target_properties(Logger PROPERTIES LINKER_LANGUAGE CXX)
target_compile_features(Logger PRIVATE cxx_std_23)

# ================ LINKS ================
