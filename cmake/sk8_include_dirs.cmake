# Include directories of the PC build, in search order.
#
# Derived from docs/survey/include_dirs.txt (greedy cover of every #include in the tree), then
# curated:
#   * port/xdk_shim comes first: it provides the Xbox SDK header names (<xtl.h>, <xbox.h>, ...)
#     on PC.  packages/xenonsdk is NEVER on the path.
#   * port/compat/ppc provides <ppcintrinsics.h> / <vectorintrinsics.h> (VMX128 -> SSE).
#   * Directories that only matched a C library header name are dropped, because a -I directory
#     also answers <...> includes and would shadow the C runtime:
#         packages/xcore/dev/include/xcore/impl     (assert.h, memory.h)
#         packages/scaffold/dev/scaffold/core/math  (math.h)
#         packages/rwcore/1.01.00/include/cmn/rw/core (string.h, memory.h)
#         sk8/code/util/menu/menuitem               (float.h, error.h)
#         packages/eacore_locale/.../eacore/locale  (locale.h)
#         packages/PlasmaSDK/.../include/fesl       (error.h, alloc.h)
#     Their users reach them relative to the including file.
#   * Version ambiguities resolved as the bulk units compile them: EASTL 1.05.01,
#     rwstdc 1.02.00, rwfilesystem 1.04.00-pr01-skate, job_util dev.
#   * Platform directories: RenderWare packages pick include/<target>.  SK8_RW_TARGET is "win32"
#     where a PC twin exists; packages still listed with xbox2 below are waiting for their lane.
#
# Paths are relative to source/ unless they start with "port/".

set(SK8_RW_TARGET win32)

set(SK8_INCLUDE_DIRS_REL
  # --- tree roots -----------------------------------------------------------------------------
  .
  sk8/code
  # --- foundation -----------------------------------------------------------------------------
  packages/EABase/2.0.13/include/common
  packages/EASTL/1.05.01/include
  packages/coreallocator/1.02.04/include
  packages/eaassert/1.00.02/include
  packages/eathread/1.10.00/include
  packages/endian/0.5.2/include
  packages/ppmalloc/1.11.03/include
  packages/xcore/dev/include
  packages/xcore/dev
  packages/job_manager/2.00.04/include
  packages/job_util/dev/include
  # --- RenderWare -----------------------------------------------------------------------------
  packages/rwstdc/1.02.00/include
  packages/rwcore/1.01.00/include/cmn
  packages/rwcore/1.01.00/include/${SK8_RW_TARGET}
  packages/rwmath/1.04.00/include
  packages/rwarena_base/1.00.01/include/cmn
  packages/rwfilesystem/1.04.00-pr01-skate/include
  packages/rwfilesystem/1.04.00-pr01-skate
  packages/rwbigfile/1.01.01/include
  packages/rwxml/1.01.00/include
  packages/rwtimer/1.00.01/include
  packages/rwcodec/dev/include
  packages/rwphysics_base/5.01.00/include/cmn
  packages/rwphysics_base/5.01.00/include/native/xbox2      # physics lane: VMX solver on the compat layer
  packages/rwphysics_base/5.01.00
  packages/renderengine_base/1.01.04/include/cmn
  packages/renderengine_base/1.01.04/include/pc             # PC target (include/xbox2 is the Xbox twin)
  packages/renderengine_base/1.01.04
  packages/imageoperate_base/5.01.00/include/cmn
  packages/imageoperate_base/5.01.00
  packages/rwaudiocore/3.02.00/include
  packages/rwmovie/2.03.00-skate/include
  packages/rwmovie/2.03.00-skate/include/3rdparty/jpeg
  packages/vp6/2.01.00/include/common
  # --- EA tech ----------------------------------------------------------------------------------
  packages/scaffold/dev
  packages/sk8generated/dev
  packages/sk8extern/dev
  packages/Lion/dev/include
  packages/lionrec/dev/include
  packages/ICE/2.95.00
  packages/eventsys/1.02.03.01
  packages/attribsys/1.1.0.0
  packages/Apt/2.03.00/include/Apt
  packages/Apt/2.03.00/source/Apt
  packages/JuiceConsole/1.7.6a/include
  packages/pegasus/0.0.22/include
  packages/pegasus/0.0.22
  packages/assman/dev/include
  packages/assmanex/dev/include
  packages/dataman/dev/include
  packages/materialman/dev/include
  packages/receffects/dev/include
  packages/receffectmaterialresolver/dev/include
  packages/challenge/0.00.02
  packages/animcommandsystem/0.00.01/include
  packages/animcommandsystem/0.00.01
  packages/colourcube/dev/include/colourcube
  packages/scope/dev/include
  packages/unit/1.04.00/include
  packages/tga/dev/include
  packages/csiscore/2.11.00/include
  packages/Localizer/1.2.0/include
  packages/Localizer/1.2.0
  packages/eacore_locale/2.00.00/include
  packages/Nicotine/1.01.00/include
  packages/GrainPlayer/1.00.00/include
  packages/spch/3.21.00/include
  packages/path/5.03.00-sk8/include
  packages/path/5.03.00-sk8
  packages/realmemcard_core/1.00.03-pr02/include
  packages/realmemcard_xenon/5.00.02-pr02/include           # save lane: compiled as is on the XContent shim
  packages/realmemcard_xenon/5.00.02-pr02
  packages/lua/5.1.rc4/src
  packages/xceedzip/5.0.0-12/include
  packages/xceedzip/5.0.0-12/include/xceedzip
  packages/xceedzip/5.0.0-12/source
  # --- network / tooling ------------------------------------------------------------------------
  packages/dirtysdk/5.4.1/core/include
  packages/dirtysdk/5.4.1
  packages/PlasmaSDK/3.5.0.0/include
  packages/PlasmaSDK/3.5.0.0/source/include
  packages/sk8network/dev/sk8network
  packages/netdriver/dev/include
  packages/GameTalk/1.8.0/include
  packages/GameTalk/1.8.0
  packages/massive/3.3.0.17/include
  packages/massive/3.3.0.17/source
  packages/trap2/1.02.00-190099-pr03/include
  # PlasmaSDK's private EASTL copy (namespace plasma_eastl) last: only "eastl/..." spellings that
  # the main EASTL does not answer reach it.
  packages/PlasmaSDK/3.5.0.0/packages/eastl/include
)

set(SK8_INCLUDE_DIRS)
if(NOT WIN32)
  # POSIX hosts: <windows.h>, <io.h>, <direct.h> ... of the Win32 subset (docs/linux_port.md)
  list(APPEND SK8_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/port/compat/win32/include)
endif()
list(APPEND SK8_INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/port/xdk_shim
  ${CMAKE_SOURCE_DIR}/port/compat/ppc
  ${CMAKE_SOURCE_DIR}/port/platform/include
  ${CMAKE_SOURCE_DIR}/port/renderengine_pc/include   # rw4w32_abi.h, re_pc_*.h (renderengine PC target)
  ${CMAKE_SOURCE_DIR}/port/shaders/out                # postfx/*.h: RWSH post-FX programs (build_shaders.py)
)
foreach(_d IN LISTS SK8_INCLUDE_DIRS_REL)
  if(NOT IS_DIRECTORY ${CMAKE_SOURCE_DIR}/source/${_d})
    message(FATAL_ERROR "sk8_include_dirs.cmake: missing include directory source/${_d}")
  endif()
  list(APPEND SK8_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/source/${_d})
endforeach()
