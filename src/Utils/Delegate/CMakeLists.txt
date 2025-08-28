# ================ Delegate ================
file(GLOB CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
file(GLOB IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(DELEGATE_FILES ${CPP_FILES} ${HPP_FILES} ${IXX_FILES})

add_library(Delegate STATIC ${DELEGATE_FILES})

set_target_properties(Delegate PROPERTIES FOLDER "Utils/Delegate")
set_target_properties(Delegate PROPERTIES LINKER_LANGUAGE CXX)
target_compile_features(Delegate PRIVATE cxx_std_23)

# ================ LINKS ================
target_link_libraries(Delegate PRIVATE Logger)