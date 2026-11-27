cmake_minimum_required(VERSION 3.20)
project(sk8video LANGUAGES C CXX)

# VP6 movie decoder prototype: the game's vp6 2.01.00 decode/cmn sources plus a portable critical path
# (vp6_pc/criticalpath_pc.cpp) in place of decode/xenon. Uses the main build's include directories and
# definitions (cmake/sk8_include_dirs.cmake, cmake/sk8_compile.cmake) without the rest of the game.

set(SK8_REPO "${CMAKE_CURRENT_SOURCE_DIR}/../..")
get_filename_component(SK8_REPO "${SK8_REPO}" ABSOLUTE)
set(CMAKE_CXX_STANDARD 14)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# include dirs: the main build's list, rebased (it is written relative to source/ and ${CMAKE_SOURCE_DIR})
set(CMAKE_SOURCE_DIR "${SK8_REPO}")   # the file checks its directories against the main tree
include(${SK8_REPO}/cmake/sk8_include_dirs.cmake)
set(_inc "${SK8_REPO}/port/xdk_shim" "${SK8_REPO}/port/compat/ppc" "${SK8_REPO}/port/platform/include")
foreach(_d IN LISTS SK8_INCLUDE_DIRS_REL)
  string(REPLACE "${CMAKE_SOURCE_DIR}" "${SK8_REPO}" _d "${_d}")
  if(IS_ABSOLUTE "${_d}")
    list(APPEND _inc "${_d}")
  else()
    list(APPEND _inc "${SK8_REPO}/source/${_d}")
  endif()
endforeach()

set(_vp6 ${SK8_REPO}/source/packages/vp6/2.01.00/source/decode/cmn)
set(VP6_DECODE_SOURCES
  ${_vp6}/DFrameR.c ${_vp6}/FrameIni.c ${_vp6}/Huffman.c ${_vp6}/TokenEntropy.c ${_vp6}/allocator.c
  ${_vp6}/boolhuff.c ${_vp6}/borders.c ${_vp6}/decodembs.c ${_vp6}/decodemode.c ${_vp6}/decodemv.c
  ${_vp6}/duck_mem.c ${_vp6}/idctpart.c ${_vp6}/pb_globals.c ${_vp6}/postproc.c ${_vp6}/quantize.c
  ${_vp6}/vfwpbdll_if.c ${_vp6}/vputil.c)
set_source_files_properties(${VP6_DECODE_SOURCES} PROPERTIES LANGUAGE CXX)

add_executable(vp6_test vp6_pc/vp6_test.cpp vp6_pc/criticalpath_pc.cpp vp6_pc/stubs_pc.cpp ${VP6_DECODE_SOURCES})
target_include_directories(vp6_test PRIVATE ${_vp6} ${_inc})
target_compile_definitions(vp6_test PRIVATE EA_PLATFORM_WINDOWS=1 SK8_PC=1 WIN32 _WINDOWS WIN32_LEAN_AND_MEAN NOMINMAX
  _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES SK8_VMX_FMA=1)
target_compile_options(vp6_test PRIVATE -w -fms-extensions -fms-compatibility -fdelayed-template-parsing -mavx2 -mfma)
