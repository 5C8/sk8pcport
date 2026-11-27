# Whole-program optimisation options of the PC build: optimisation level, ThinLTO and profile-guided
# optimisation (clang IR PGO, as the sk83 / skate3recomp builds). Applied to every target below the
# top-level CMakeLists (the game libraries, sk8_platform, the RHI, renderengine_pc, SDL3), so it is
# included before the first add_subdirectory. docs/perf_profile.md has the measurements.
#
#   SK8_OPT_LEVEL  ""  = the configuration's level (RelWithDebInfo: -O2); "-O3" overrides it.
#   SK8_LTO        OFF | THIN   ThinLTO (lld-link / ld.lld does the cross-module step; llvm-ar archives bitcode).
#   SK8_PGO        AUTO | GEN | USE | OFF
#       GEN   instrumented build: counters dumped to SK8_PGO_RAW_DIR/sk8pc-<pid>.profraw every 5 s
#             (port/sk8pc/pgo_dump.cpp: test games are killed, the at-exit dump never runs).
#             Needs the i386 profile runtime, which LLVM's Windows installer does not ship:
#             tools/pgo/build_profile_rt.sh builds clang_rt.profile.lib for the installed clang into
#             SK8_PGO_RT_DIR. Build GEN in its own directory, never the normal one.
#       USE   optimise with SK8_PGO_PROFILE (llvm-profdata merge -o pgo/sk8pc.profdata <raw dir>/*.profraw).
#       AUTO  USE when SK8_PGO_PROFILE exists, else nothing (the default).
#   Training: tools/pgo/pgo_train.ps1.

set(SK8_OPT_LEVEL "" CACHE STRING "Optimisation level override (empty: the configuration's; e.g. -O3)")
set(SK8_LTO "OFF" CACHE STRING "Link-time optimisation: OFF or THIN")
set_property(CACHE SK8_LTO PROPERTY STRINGS OFF THIN)
set(SK8_PGO "AUTO" CACHE STRING "Profile-guided optimisation: AUTO, GEN, USE or OFF")
set_property(CACHE SK8_PGO PROPERTY STRINGS AUTO GEN USE OFF)
set(SK8_PGO_PROFILE "${CMAKE_SOURCE_DIR}/pgo/sk8pc.profdata" CACHE FILEPATH "Merged profile of SK8_PGO=USE / AUTO")
set(SK8_PGO_RAW_DIR "${CMAKE_BINARY_DIR}/pgo-raw" CACHE PATH "Where a SK8_PGO=GEN build writes its .profraw files")
option(SK8_PGO_GEN_NO_DEBUG_INFO "SK8_PGO=GEN: build without debug info (-g0: disk and link time)" ON)
set(SK8_PGO_RT_DIR "${CMAKE_SOURCE_DIR}/pgo/clang_rt_profile_i386" CACHE PATH
    "Directory with the i386 clang_rt.profile.lib of the installed clang (tools/pgo/build_profile_rt.sh)")

set(SK8_PGO_MODE OFF)
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  # nothing: the options below are clang's
elseif(SK8_PGO STREQUAL "GEN")
  set(SK8_PGO_MODE GEN)
elseif(SK8_PGO STREQUAL "USE" OR (SK8_PGO STREQUAL "AUTO" AND EXISTS "${SK8_PGO_PROFILE}"))
  if(NOT EXISTS "${SK8_PGO_PROFILE}")
    message(FATAL_ERROR "SK8_PGO=USE: ${SK8_PGO_PROFILE} does not exist")
  endif()
  set(SK8_PGO_MODE USE)
endif()

set(_sk8_opt)
if(SK8_OPT_LEVEL)
  list(APPEND _sk8_opt ${SK8_OPT_LEVEL})     # after the configuration's -O2: the last -O wins
endif()
if(SK8_LTO STREQUAL "THIN")
  list(APPEND _sk8_opt -flto=thin)
  # Incremental relinks: lld keeps the ThinLTO backend objects of unchanged modules.
  if(WIN32)   # lld-link
    if(SK8_OPT_LEVEL STREQUAL "-O3")
      add_link_options(LINKER:/opt:lldlto=3)
    endif()
    add_link_options(LINKER:/lldltocache:${CMAKE_BINARY_DIR}/lto-cache)
  else()      # ld.lld (Linux)
    if(SK8_OPT_LEVEL STREQUAL "-O3")
      add_link_options(LINKER:--lto-O3)
    endif()
    add_link_options(LINKER:--thinlto-cache-dir=${CMAKE_BINARY_DIR}/lto-cache)
  endif()
elseif(NOT SK8_LTO STREQUAL "OFF")
  message(FATAL_ERROR "SK8_LTO must be OFF or THIN, not ${SK8_LTO}")
endif()

if(SK8_PGO_MODE STREQUAL "GEN")
  if(NOT EXISTS "${SK8_PGO_RT_DIR}/clang_rt.profile.lib")
    message(FATAL_ERROR "SK8_PGO=GEN: ${SK8_PGO_RT_DIR}/clang_rt.profile.lib missing (tools/pgo/build_profile_rt.sh)")
  endif()
  file(MAKE_DIRECTORY "${SK8_PGO_RAW_DIR}")
  list(APPEND _sk8_opt -fprofile-generate)
  if(SK8_PGO_GEN_NO_DEBUG_INFO)
    list(APPEND _sk8_opt -g0)    # after the configuration's -g, so it wins
  endif()
  # Every instrumented object asks for clang_rt.profile.lib (/DEFAULTLIB); this is where it is.
  add_link_options(LINKER:/LIBPATH:${SK8_PGO_RT_DIR})
  message(STATUS "Skate1PC: PGO instrumented build (raw profiles -> ${SK8_PGO_RAW_DIR})")
elseif(SK8_PGO_MODE STREQUAL "USE")
  list(APPEND _sk8_opt "-fprofile-use=${SK8_PGO_PROFILE}"
       -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-profile-instr-missing -Wno-backend-plugin)
  message(STATUS "Skate1PC: PGO using ${SK8_PGO_PROFILE}")
endif()

if(_sk8_opt)
  add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:${_sk8_opt}>")
endif()

# sk8_pgo_target(<target>): per-target parts (after the target exists): the GEN dumper and the USE
# rebuild-on-new-profile dependency.
function(sk8_pgo_target tgt)
  if(SK8_PGO_MODE STREQUAL "GEN")
    target_compile_definitions(${tgt} PRIVATE SK8_PGO_GEN "SK8_PGO_RAW_DIR=\"${SK8_PGO_RAW_DIR}\"")
  elseif(SK8_PGO_MODE STREQUAL "USE")
    get_target_property(_srcs ${tgt} SOURCES)
    set_property(SOURCE ${_srcs} TARGET_DIRECTORY ${tgt} APPEND PROPERTY OBJECT_DEPENDS "${SK8_PGO_PROFILE}")
  endif()
endfunction()
