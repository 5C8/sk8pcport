# Third-party build dependencies, pinned (version + SHA-256) and downloaded at configure time when no local copy is
# given. Each one can be pointed at a local tree instead (offline builds):
#
#   SK8_SDL3_DIR             SDL 3 source tree             (default: download libsdl-org/SDL 8bf3b72, 3.4 branch)
#   SK8RHI_VULKAN_DEPS_DIR   a folder with vulkan-headers/, volk/, vulkan-memory-allocator/
#                                                          (default: download Vulkan-Headers v1.4.343, volk 1.4.304,
#                                                           VulkanMemoryAllocator 1d8f600)
#   RE_PC_DXC                dxc with SPIR-V support       (default: download DirectXShaderCompiler v1.9.2609)
#   SK8_FFMPEG_DIR           FFmpeg 8.0 source tree        (default: download ffmpeg-8.0.tar.xz; only the XMA decoder
#                                                           files are compiled, into sk8xma, LGPL-2.1-or-later)
#
# Downloads go to SK8_DOWNLOAD_DIR (default <build>/_downloads) and are unpacked under <build>/_deps.

set(SK8_DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/_downloads" CACHE PATH "Where pinned third-party archives are downloaded")

# sk8_fetch_archive(<name> <url> <sha256> <out var>): download (once), check the hash, unpack into <build>/_deps/<name>;
# <out var> = the archive's single top-level folder (or the unpack folder when it has several entries).
function(sk8_fetch_archive name url sha256 out)
  set(_dir "${CMAKE_BINARY_DIR}/_deps/${name}")
  string(REGEX MATCH "[^/]+$" _file "${url}")
  set(_archive "${SK8_DOWNLOAD_DIR}/${name}-${_file}")
  if(NOT EXISTS "${_dir}/.sk8_${sha256}")
    if(NOT EXISTS "${_archive}")
      message(STATUS "Skate1PC: downloading ${name} (${url})")
      file(DOWNLOAD "${url}" "${_archive}.part" EXPECTED_HASH SHA256=${sha256} STATUS _st TLS_VERIFY ON)
      list(GET _st 0 _rc)
      if(NOT _rc EQUAL 0)
        file(REMOVE "${_archive}.part")
        message(FATAL_ERROR "Skate1PC: download of ${name} failed (${_st}). Download ${url} yourself, or set the "
                            "matching *_DIR option to a local copy (cmake/sk8_deps.cmake).")
      endif()
      file(RENAME "${_archive}.part" "${_archive}")
    else()
      file(SHA256 "${_archive}" _have)
      if(NOT _have STREQUAL sha256)
        message(FATAL_ERROR "Skate1PC: ${_archive} has SHA-256 ${_have}, expected ${sha256}; delete it to download again")
      endif()
    endif()
    file(REMOVE_RECURSE "${_dir}")
    file(ARCHIVE_EXTRACT INPUT "${_archive}" DESTINATION "${_dir}")
    file(TOUCH "${_dir}/.sk8_${sha256}")
  endif()
  file(GLOB _entries LIST_DIRECTORIES true "${_dir}/*")
  list(FILTER _entries EXCLUDE REGEX "/\\.sk8_[0-9a-f]+$")
  list(LENGTH _entries _n)
  if(_n EQUAL 1 AND IS_DIRECTORY "${_entries}")
    set(${out} "${_entries}" PARENT_SCOPE)
  else()
    set(${out} "${_dir}" PARENT_SCOPE)
  endif()
endfunction()

# --- SDL 3 (zlib licence): window / input / audio on Linux, pads + the first-run window on Windows.
set(SK8_SDL3_DIR "" CACHE PATH "SDL3 source tree (3.2 or newer); empty: download the pinned version")
if(NOT SK8_SDL3_DIR)
  sk8_fetch_archive(sdl3
    "https://github.com/libsdl-org/SDL/archive/8bf3b7215ad9fc3deb583c6a3a37c6c67f2e24e4.tar.gz"
    bb4f83f5d6041c3a22186cdac4e15ed71e4127a1a8532dbb382f4b730a334b61 _sk8_sdl3)
  set(SK8_SDL3_DIR "${_sk8_sdl3}" CACHE PATH "SDL3 source tree (3.2 or newer); empty: download the pinned version" FORCE)
endif()

# --- Vulkan headers, volk, Vulkan Memory Allocator (Apache-2.0 / MIT, MIT, MIT): the RHI's Vulkan back end.
set(SK8RHI_VULKAN_DEPS_DIR "" CACHE PATH "Folder with vulkan-headers/, volk/, vulkan-memory-allocator/; empty: download")
if(NOT SK8RHI_VULKAN_DEPS_DIR)
  sk8_fetch_archive(vulkan-headers
    "https://github.com/KhronosGroup/Vulkan-Headers/archive/49f1a381e2aec33ef32adf4a377b5a39ec016ec4.tar.gz"
    6d7f8b67ba8f1e48dc8a9761510542eae8e1cd1f4918096ec283800b25fe2f90 _vkh)
  sk8_fetch_archive(volk
    "https://github.com/zeux/volk/archive/0b17a763ba5643e32da1b2152f8140461b3b7345.tar.gz"
    4befdf3b194bf39ad325391611e29da51bb0dfbe7fda028d3dfa1d837d48c2fb _volk)
  sk8_fetch_archive(vulkan-memory-allocator
    "https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/archive/1d8f600fd424278486eade7ed3e877c99f0846b1.tar.gz"
    04b278f5a185ef75a7ea988e0e76ddd0b2f2186bf56dd90625159972a47dcb3b _vma)
  # port/rhi expects the three side by side (the layout of a vendored thirdparty/ folder).
  set(_vkdeps "${CMAKE_BINARY_DIR}/_deps/vulkan")
  foreach(_p vulkan-headers:_vkh volk:_volk vulkan-memory-allocator:_vma)
    string(REPLACE ":" ";" _p "${_p}")
    list(GET _p 0 _name)
    list(GET _p 1 _var)
    if(NOT EXISTS "${_vkdeps}/${_name}")
      file(MAKE_DIRECTORY "${_vkdeps}")
      file(COPY "${${_var}}/" DESTINATION "${_vkdeps}/${_name}")
    endif()
  endforeach()
  set(SK8RHI_VULKAN_DEPS_DIR "${_vkdeps}" CACHE PATH
      "Folder with vulkan-headers/, volk/, vulkan-memory-allocator/; empty: download" FORCE)
endif()

# --- FFmpeg 8.0 (LGPL-2.1-or-later): the XMA decoder library sk8xma (port/audio/xma).
set(SK8_FFMPEG_DIR "" CACHE PATH "FFmpeg 8.0 source tree for sk8xma (empty: download the 8.0 release)")
if(NOT SK8_FFMPEG_DIR)
  sk8_fetch_archive(ffmpeg "https://ffmpeg.org/releases/ffmpeg-8.0.tar.xz"
    b2751fccb6cc4c77708113cd78b561059b6fa904b24162fa0be2d60273d27b8e _ffmpeg)
  set(SK8_FFMPEG_DIR "${_ffmpeg}" CACHE PATH "FFmpeg 8.0 source tree for sk8xma (empty: download the 8.0 release)" FORCE)
endif()

# --- DirectX Shader Compiler (MIT / LLVM licence; build tool only, not shipped): the PC shaders (DXIL + SPIR-V).
set(RE_PC_DXC "" CACHE FILEPATH "dxc with SPIR-V support (DirectXShaderCompiler release); empty: download")
if(NOT RE_PC_DXC)
  if(CMAKE_HOST_WIN32)
    sk8_fetch_archive(dxc
      "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/dxc_2026_09_29.zip"
      ad31b1fc8443175d204f77a611fdb3ef2ec42759bdc2f1167368de24a4a7e7f1 _dxc)
    set(_dxc_exe "${_dxc}/bin/x64/dxc.exe")
  else()
    sk8_fetch_archive(dxc
      "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/linux_dxc_2026_09_28.x86_x64.tar.gz"
      96faadc7f5c282d2ffda49804beb4c3ee38127bc252b723234e3c5cdf7aa39a1 _dxc)
    set(_dxc_exe "${_dxc}/bin/dxc")
    file(CHMOD "${_dxc_exe}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
  endif()
  set(RE_PC_DXC "${_dxc_exe}" CACHE FILEPATH "dxc with SPIR-V support (DirectXShaderCompiler release); empty: download" FORCE)
endif()

# --- The PC shaders (port/shaders/out): compiled from the shader sources in this tree by
# port/shaders/tools/build_shaders.py with RE_PC_DXC. They must exist before the render code is configured (see the
# completeness check in CMakeLists.txt), so a tree without them builds them here, once.
option(SK8_BUILD_SHADERS "Run port/shaders/tools/build_shaders.py at configure time when port/shaders/out is missing" ON)
if(SK8_BUILD_SHADERS AND NOT EXISTS "${CMAKE_SOURCE_DIR}/port/shaders/out/manifest.json")
  find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
  cmake_host_system_information(RESULT _ncpu QUERY NUMBER_OF_LOGICAL_CORES)
  message(STATUS "Skate1PC: building the PC shaders (port/shaders/tools/build_shaders.py, ${RE_PC_DXC})")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "RE_DXC=${RE_PC_DXC}"
            "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/port/shaders/tools/build_shaders.py" -j ${_ncpu}
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "Skate1PC: build_shaders.py failed (${_rc}):\n${_out}")
  endif()
  string(REGEX MATCH "[^\n]*\n?[^\n]*$" _tail "${_out}")
  message(STATUS "Skate1PC: shaders built: ${_tail}")
endif()
