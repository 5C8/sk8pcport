cmake_minimum_required(VERSION 3.20)
project(sk8audio LANGUAGES C CXX)

# Skate 1 PC audio tools (standalone; the game build adds port/audio/xma and port/audio/pc itself):
#   sk8xma          shared library: FFmpeg 8's XMA decoder (LGPL-2.1+) behind a small C API (xma/sk8xma.h)
#   sk8audio_proto  host tool: EA-XMA decode through sk8xma, XAS1 round trip, timings
#   sk8xma_census   decodes every EA-XMA sound of the data and checks its length (tools/xma_census.cpp)
#
#   cmake -S port/audio -B port/audio/build-audio -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
#         -DCMAKE_C_COMPILER_TARGET=i686-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=i686-pc-windows-msvc
#         [-DSK8_FFMPEG_DIR=<FFmpeg 8.0 tree>]

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory(xma)

add_executable(sk8audio_proto proto/main.cpp proto/eaxma_soft.cpp proto/xas1.cpp)
target_link_libraries(sk8audio_proto PRIVATE sk8xma)

add_executable(sk8xma_census tools/xma_census.cpp)
target_link_libraries(sk8xma_census PRIVATE sk8xma_loader)

if(WIN32)
  target_compile_definitions(sk8audio_proto PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_definitions(sk8xma_census PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
