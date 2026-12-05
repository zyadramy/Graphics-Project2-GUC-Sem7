
cmake_minimum_required(VERSION 3.10)
project(OpenGLStarter)

add_subdirectory(external/glfw-3.5.1)
add_subdirectory(external/glm)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)

add_executable(OpenGLStarter
    src/main.cpp
    src/audio/miniaudio.cpp # AU1: the audio library, compiled once in its own file
)

target_include_directories(OpenGLStarter PRIVATE external/glad/include)
# AU1: miniaudio (one header, public domain). SYSTEM keeps its own warnings out of our build output.
target_include_directories(OpenGLStarter SYSTEM PRIVATE external/miniaudio)
target_link_libraries(OpenGLStarter PRIVATE glfw OpenGL::GL glm::glm)