cmake_minimum_required(VERSION 3.20)
project(sk8conv LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Library: everything the game links for its first-run conversion.
# Type descriptions live in src/types_*.cpp. To add a lane's types, add a file here and call its
# register function from sk8::register_all_types() in src/typedesc.cpp (see README.md).
add_library(sk8conv STATIC
  src/io.cpp
  src/job.cpp
  src/refpack.cpp
  src/big.cpp
  src/arena.cpp
  src/stream.cpp
  src/rwnames.cpp
  src/typedesc.cpp
  src/types_core.cpp
  src/types_simple.cpp
  src/source.cpp
  src/xiso.cpp
  src/ps3iso.cpp
  src/import.cpp
  src/census.cpp
  src/convert.cpp
  src/selftest.cpp
  src/selftest_swap.cpp
)
# pegasus lane: every src/types_pegasus*.cpp
file(GLOB SK8CONV_PEGASUS_SOURCES CONFIGURE_DEPENDS src/types_pegasus*.cpp)
target_sources(sk8conv PRIVATE ${SK8CONV_PEGASUS_SOURCES})
# collision lane + container / stream / tree stage
target_sources(sk8conv PRIVATE
  src/types_collision.cpp
  src/selftest_collision.cpp
  src/stream_out.cpp
  src/container_out.cpp
  src/tree.cpp
  src/selftest_tree.cpp
)
target_include_directories(sk8conv PUBLIC include)
if(WIN32)
  target_compile_definitions(sk8conv PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR MSVC)
  target_compile_options(sk8conv PRIVATE /W4)
else()
  target_compile_options(sk8conv PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
find_package(Threads REQUIRED)
target_link_libraries(sk8conv PUBLIC Threads::Threads)

add_executable(sk8convert cli/main.cpp cli/cc_commands.cpp cli/fmt_commands.cpp cli/src_commands.cpp cli/embedded_shaders.cpp)
target_link_libraries(sk8convert PRIVATE sk8conv)
# 32-bit Windows (the game's first-run import helper): the whole 4 GB address space instead of 2 GB
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  target_link_options(sk8convert PRIVATE -Xlinker /LARGEADDRESSAWARE)
endif()

# non-arena formats: registry + one src/fmt_*.cpp per format (include/sk8conv/fileconv.h)
target_sources(sk8conv PRIVATE src/fileconv.cpp)
file(GLOB SK8CONV_FORMAT_SOURCES CONFIGURE_DEPENDS src/fmt_*.cpp)
target_sources(sk8conv PRIVATE ${SK8CONV_FORMAT_SOURCES})

# renderengine lane: textures (Xenos -> DDS), vertex / index buffers, PC layouts (rw4w32_abi.h)
target_sources(sk8conv PRIVATE
  src/types_renderengine.cpp
  src/texture_xenos.cpp
  src/vertex_swap.cpp
  src/renderengine_pc.cpp
  src/ps3_renderengine.cpp
  src/selftest_renderengine.cpp
)
target_include_directories(sk8conv PRIVATE ../renderengine_pc/include)
add_executable(sk8re cli/re_main.cpp)
target_link_libraries(sk8re PRIVATE sk8conv)

# mods: the mods' optional data steps (sk8convert --skate3 <copy>; mods/sk8mods/convert/mod_data.h). Not there
# without the mods framework.
if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/../../mods/sk8mods/convert/convert.cmake)
  include(${CMAKE_CURRENT_LIST_DIR}/../../mods/sk8mods/convert/convert.cmake)
endif()
