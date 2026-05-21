cmake_minimum_required(VERSION 3.16)
project(CamDepthMap CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GLEW REQUIRED)

set(FFGL_DIR "${CMAKE_SOURCE_DIR}/../ffgl" CACHE PATH "FFGL SDK root")
set(FFGL_LIB "${FFGL_DIR}/source/lib")

file(GLOB_RECURSE FFGL_SRCS
    "${FFGL_LIB}/ffgl/*.cpp"
    "${FFGL_LIB}/ffglex/*.cpp"
)

add_library(CamDepthMap SHARED
    Plugin.cpp
    Plugin.h
    ${FFGL_SRCS}
)

target_include_directories(CamDepthMap PRIVATE
    ${FFGL_LIB}
    ${FFGL_LIB}/ffgl
    ${FFGL_LIB}/ffglex
)

target_link_libraries(CamDepthMap PRIVATE GLEW::GLEW opengl32)

set_target_properties(CamDepthMap PROPERTIES
    PREFIX ""
    SUFFIX ".dll"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release"
)
