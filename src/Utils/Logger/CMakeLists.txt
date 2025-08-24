# ================ Logger ================
file(GLOB LOG_HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
set(LOG_FILES ${LOG_HPP_FILES})

add_library(Logger STATIC ${LOG_FILES})
set_target_properties(Logger PROPERTIES FOLDER "Utils/Logger")
set_target_properties(Logger PROPERTIES LINKER_LANGUAGE CXX)

# ================ LINKS ================
