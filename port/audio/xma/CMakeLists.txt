# sk8xma: the game's XMA decoder, a shared library of FFmpeg 8.0 code (LGPL-2.1-or-later) behind the C API
# of sk8xma.h. Kept a separate DLL / .so that the game loads at run time (sk8xma_loader.c), so users can
# replace it (LGPL 2.1 section 6); licence notice and source pointer: port/audio/THIRD_PARTY.
#
# FFmpeg source: SK8_FFMPEG_DIR (an FFmpeg 8.0 tree, tag n8.0), else fetched from FFmpeg's git at configure
# time. Only portable C is built (config: ffcfg/config.h, every ARCH_* 0): the same sources serve x86, x64,
# ARM64, Windows, Linux and Android. The library compiles libavcodec/wmaprodec.c unmodified (sk8xma.c
# includes it) plus the libavcodec / libavutil files it calls.

cmake_minimum_required(VERSION 3.20)

set(SK8_FFMPEG_DIR "" CACHE PATH "FFmpeg 8.0 source tree for sk8xma (empty: fetch tag n8.0)")
set(SK8_FFMPEG_TAG "n8.0")
if(NOT SK8_FFMPEG_DIR)
  include(FetchContent)
  FetchContent_Declare(sk8_ffmpeg
    GIT_REPOSITORY https://git.ffmpeg.org/ffmpeg.git
    GIT_TAG ${SK8_FFMPEG_TAG}
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE)
  FetchContent_GetProperties(sk8_ffmpeg)
  if(NOT sk8_ffmpeg_POPULATED)
    FetchContent_Populate(sk8_ffmpeg)
  endif()
  set(_ff ${sk8_ffmpeg_SOURCE_DIR})
else()
  set(_ff ${SK8_FFMPEG_DIR})
endif()
if(NOT EXISTS ${_ff}/libavcodec/wmaprodec.c)
  message(FATAL_ERROR "sk8xma: no FFmpeg source at '${_ff}'")
endif()
file(READ ${_ff}/RELEASE _ffrel)
string(STRIP "${_ffrel}" _ffrel)
if(NOT _ffrel MATCHES "^8\\.")
  message(WARNING "sk8xma: FFmpeg ${_ffrel} at ${_ff}; the library is written against 8.0")
endif()

# Files FFmpeg's configure would generate.
set(_gen ${CMAKE_CURRENT_BINARY_DIR}/ffgen)
file(WRITE ${_gen}/libavutil/ffversion.h.in
  "#ifndef AVUTIL_FFVERSION_H\n#define AVUTIL_FFVERSION_H\n#define FFMPEG_VERSION \"${_ffrel} (sk8xma)\"\n#endif\n")
configure_file(${_gen}/libavutil/ffversion.h.in ${_gen}/libavutil/ffversion.h COPYONLY)
file(WRITE ${_gen}/libavutil/avconfig.h.in
  "#ifndef AVUTIL_AVCONFIG_H\n#define AVUTIL_AVCONFIG_H\n#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__\n#define AV_HAVE_BIGENDIAN 1\n#else\n#define AV_HAVE_BIGENDIAN 0\n#endif\n#define AV_HAVE_FAST_UNALIGNED 0\n#endif\n")
configure_file(${_gen}/libavutil/avconfig.h.in ${_gen}/libavutil/avconfig.h COPYONLY)
file(WRITE ${_gen}/config_components.h.in
  "#ifndef FFMPEG_CONFIG_COMPONENTS_H\n#define FFMPEG_CONFIG_COMPONENTS_H\n#define CONFIG_WMAPRO_DECODER 1\n#define CONFIG_XMA1_DECODER 1\n#define CONFIG_XMA2_DECODER 1\n#endif\n")
configure_file(${_gen}/config_components.h.in ${_gen}/config_components.h COPYONLY)

set(_c ${_ff}/libavcodec)
set(_u ${_ff}/libavutil)
set(SK8XMA_FFMPEG_SOURCES
  # libavcodec: what wmaprodec.c's frame decoder calls (it is compiled through sk8xma.c)
  ${_c}/wma.c ${_c}/wma_common.c ${_c}/wma_freqs.c ${_c}/sinewin.c ${_c}/bitstream.c ${_c}/vlc.c
  # libavutil: MDCT (tx), float DSP, memory, logging, frames and the helpers they call
  ${_u}/tx.c ${_u}/tx_float.c ${_u}/tx_double.c ${_u}/tx_int32.c ${_u}/float_dsp.c ${_u}/mem.c ${_u}/log.c
  ${_u}/log2_tab.c ${_u}/bprint.c ${_u}/avstring.c ${_u}/error.c ${_u}/cpu.c ${_u}/channel_layout.c
  ${_u}/frame.c ${_u}/buffer.c ${_u}/audio_fifo.c ${_u}/samplefmt.c ${_u}/dict.c ${_u}/side_data.c
  ${_u}/imgutils.c ${_u}/pixdesc.c ${_u}/hwcontext.c ${_u}/rational.c ${_u}/mathematics.c ${_u}/intmath.c
  ${_u}/time.c ${_u}/reverse.c ${_u}/opt.c ${_u}/eval.c ${_u}/parseutils.c ${_u}/random_seed.c
  ${_u}/sha.c ${_u}/utils.c ${_u}/version.c ${_u}/refstruct.c ${_u}/fifo.c ${_u}/avsscanf.c ${_u}/float_scalarproduct.c
)
# Only the files that exist in this FFmpeg version (8.0 moved a few helpers around).
set(_srcs)
foreach(f IN LISTS SK8XMA_FFMPEG_SOURCES)
  if(EXISTS ${f})
    list(APPEND _srcs ${f})
  endif()
endforeach()

add_library(sk8xma SHARED sk8xma.c ${_srcs})
target_include_directories(sk8xma PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/ffcfg     # config.h
  ${_gen}                               # config_components.h, libavutil/avconfig.h, libavutil/ffversion.h
  ${_ff})
target_compile_definitions(sk8xma PRIVATE HAVE_AV_CONFIG_H _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS
                                          _CRT_NONSTDC_NO_WARNINGS SK8XMA_BUILD)
set_target_properties(sk8xma PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS ON
                                        C_VISIBILITY_PRESET hidden)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(sk8xma PRIVATE -w -O2 -fno-math-errno)
endif()
if(WIN32)
  target_link_libraries(sk8xma PRIVATE bcrypt)
else()
  target_link_libraries(sk8xma PRIVATE m pthread)
endif()
# Beside the game executable (the loader looks there first).
set_target_properties(sk8xma PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
                                        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# The game side: run-time binding (not LGPL code; no link dependency on sk8xma).
add_library(sk8xma_loader STATIC sk8xma_loader.c)
target_include_directories(sk8xma_loader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(NOT WIN32)
  target_link_libraries(sk8xma_loader PUBLIC ${CMAKE_DL_LIBS} pthread)
endif()
