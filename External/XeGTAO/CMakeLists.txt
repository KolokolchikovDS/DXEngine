# ================ XeGTAO ================
# Header-only GTAO integration files (XeGTAO.h / XeGTAO.hlsli), MIT, see README.md.
add_library(XeGTAO INTERFACE)
target_include_directories(XeGTAO SYSTEM INTERFACE ${CMAKE_CURRENT_LIST_DIR})
set_target_properties(XeGTAO PROPERTIES FOLDER "External/XeGTAO")
