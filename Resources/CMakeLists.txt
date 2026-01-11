# ================ ASSETS DEPLOYMENT ================
set(DESTINATION_DIR "${CMAKE_BINARY_DIR}/out/$<CONFIG>/bin/Resources")
set(SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Assets")

add_custom_target(CopyResources
    COMMAND ${CMAKE_COMMAND} -E make_directory "${DESTINATION_DIR}"
    
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${SOURCE_DIR}" "${DESTINATION_DIR}"
    
    COMMENT "Deploying Resources..."
    VERBATIM
)

set_target_properties(CopyResources PROPERTIES FOLDER "Internal")