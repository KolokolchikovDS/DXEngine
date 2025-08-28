# ================ TIMER ================
file(GLOB CPP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB IXX_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.ixx")
set(TIMER_FILES ${CPP_FILES} ${IXX_FILES})
add_library(Timer STATIC ${TIMER_FILES})
target_compile_features(Timer PRIVATE cxx_std_23)
set_target_properties(Timer PROPERTIES FOLDER "Utils/Timer")

# ================ LINKS ================