cmake_minimum_required(VERSION 3.21)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/global.cmake)
project(NPSChart)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCE_FILES src/*.cpp)
add_library(${CMAKE_PROJECT_NAME} SHARED ${SOURCE_FILES})

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE include)
target_include_directories(${CMAKE_PROJECT_NAME} SYSTEM PRIVATE extern/includes)

include(${CMAKE_CURRENT_LIST_DIR}/extern.cmake)
