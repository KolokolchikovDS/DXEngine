project(mikktspace LANGUAGES C)

add_library(mikktspace STATIC mikktspace.c)

target_include_directories(mikktspace PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
)
