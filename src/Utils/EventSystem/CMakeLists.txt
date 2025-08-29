# ================ Delegate ================
file(GLOB CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB HPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
file(GLOB IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(LIB_FILES ${CPP_FILES} ${HPP_FILES} ${IXX_FILES})

add_library(EventSystem STATIC ${LIB_FILES})

set_target_properties(EventSystem PROPERTIES FOLDER "Utils/EventSystem")
set_target_properties(EventSystem PROPERTIES LINKER_LANGUAGE CXX)
target_compile_features(EventSystem PRIVATE cxx_std_23)

# ================ LINKS ================
target_link_libraries(EventSystem PRIVATE Logger)