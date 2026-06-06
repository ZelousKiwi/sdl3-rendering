cmake_minimum_required(VERSION 4.0)

set( CMAKE_CXX_COMPILER "C://msys64/ucrt64/bin/g++.exe" )
set( CMAKE_C_COMPILER "C://msys64/ucrt64/bin/gcc.exe" )

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

project(render)

add_executable(render
    src/main.cpp
)

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.vert"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.glsl.vert"
    COMMENT "Compiling vertex shader...."
    COMMAND glslc "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.glsl.vert" -o 
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.vert"
)
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.frag"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.glsl.frag"
    COMMENT "Compiling fragment shader...."
    COMMAND glslc "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.glsl.frag" -o 
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.frag"
)

add_custom_target(shaders DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.spv.frag"
)
add_dependencies(render shaders)



target_include_directories(render PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../external/SDL3-3.4.4/x86_64-w64-mingw32/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../external
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders
)

target_link_libraries(render PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../external/SDL3-3.4.4/x86_64-w64-mingw32/lib/libSDL3.dll.a
)