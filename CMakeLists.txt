cmake_minimum_required(VERSION 3.21)

if(DEFINED ENV{ANDROID_NDK_HOME})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{ANDROID_NDK_HOME}/build/cmake/android.toolchain.cmake" CACHE PATH "" FORCE)
endif()
set(ANDROID_ABI "arm64-v8a" CACHE STRING "" FORCE)
set(ANDROID_PLATFORM "android-29" CACHE STRING "" FORCE)
set(ANDROID_STL "c++_static" CACHE STRING "" FORCE)

project(npschart VERSION 1.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(COMPILE_ID "npschart")
set(SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

macro(RECURSE_FILES return_list)
    file(GLOB_RECURSE new_list ${ARGN})
    set(${return_list} ${${return_list}} ${new_list})
endmacro()

file(GLOB_RECURSE CPP_FILES "${SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE C_FILES "${SOURCE_DIR}/*.c")

add_library(${COMPILE_ID} SHARED ${CPP_FILES} ${C_FILES})

target_include_directories(${COMPILE_ID} PRIVATE "${INCLUDE_DIR}")
target_include_directories(${COMPILE_ID} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/shared")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/bs-cordl/include")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/fmt/fmt/include")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/libil2cpp/il2cpp/libil2cpp")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/libil2cpp/il2cpp/external/baselib/Include")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/libil2cpp/il2cpp/external/baselib/Platforms/Android/Include")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/paper2_scotland2/shared/utfcpp/source")
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/bsml/include/submodules/css-color-parser-cpp")

target_compile_definitions(${COMPILE_ID} PRIVATE VERSION="1.5.0" MOD_ID="npschart" FMT_HEADER_ONLY)
target_compile_options(${COMPILE_ID} PRIVATE -frtti -fexceptions -O3 -Wno-invalid-offsetof)

target_link_libraries(${COMPILE_ID} PRIVATE log)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/extern.cmake")
endif()
