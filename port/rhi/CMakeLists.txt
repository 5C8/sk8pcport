cmake_minimum_required(VERSION 3.25)

# sk8rhi: the rendering hardware interface of the Skate 1 PC port
# (docs/design_render_pc.md section 6). Builds stand-alone (this directory has
# its own presets) or as a subdirectory of the game build.
#
#   cmake --preset win32-debug && cmake --build --preset win32-debug
#   out/build/win32-debug/rhi_test/rhi_test.exe --frames 4 --screenshot out.png

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(sk8rhi LANGUAGES C CXX)
  set(SK8RHI_TOP_LEVEL ON)
else()
  set(SK8RHI_TOP_LEVEL OFF)
endif()

option(SK8RHI_D3D12 "Build the Direct3D 12 back end" ${WIN32})
option(SK8RHI_VULKAN "Build the Vulkan back end (needs Vulkan-Headers, volk and VMA)" ON)
option(SK8RHI_BUILD_TEST "Build port/rhi_test" ${SK8RHI_TOP_LEVEL})

# The Vulkan back end needs three header / source-only dependencies. No Vulkan
# SDK is assumed: they are taken from one directory holding
# vulkan-headers/include, volk/volk.{h,c} and vulkan-memory-allocator/include
# (the game build downloads pinned copies: cmake/sk8_deps.cmake). The loader
# (vulkan-1.dll / libvulkan.so) is opened at run time by volk, so nothing is linked.
set(SK8RHI_VULKAN_DEPS_DIR ""
    CACHE PATH "Directory holding vulkan-headers/, volk/ and vulkan-memory-allocator/")

set(SK8RHI_SOURCES
  src/common/rhi_common.cpp
  src/common/rhi_util.cpp
  src/common/rhi_prim.cpp
  src/common/rhi_dds.cpp
  src/platform/window_win32.cpp
  src/platform/window_sdl3.cpp     # non-Windows hosts (SK8RHI_SDL3)
)

if(SK8RHI_D3D12)
  list(APPEND SK8RHI_SOURCES src/d3d12/rhi_d3d12.cpp)
endif()

if(SK8RHI_VULKAN)
  if(EXISTS "${SK8RHI_VULKAN_DEPS_DIR}/vulkan-headers/include/vulkan/vulkan_core.h"
     AND EXISTS "${SK8RHI_VULKAN_DEPS_DIR}/volk/volk.c"
     AND EXISTS "${SK8RHI_VULKAN_DEPS_DIR}/vulkan-memory-allocator/include/vk_mem_alloc.h")
    list(APPEND SK8RHI_SOURCES
      src/vulkan/rhi_vulkan.cpp
      src/vulkan/rhi_vulkan_deps.cpp
      "${SK8RHI_VULKAN_DEPS_DIR}/volk/volk.c"
    )
  else()
    message(WARNING "sk8rhi: Vulkan dependencies not found under ${SK8RHI_VULKAN_DEPS_DIR}; "
                    "the Vulkan back end is disabled (set SK8RHI_VULKAN_DEPS_DIR).")
    set(SK8RHI_VULKAN OFF CACHE BOOL "" FORCE)
  endif()
endif()

add_library(sk8rhi STATIC ${SK8RHI_SOURCES})
target_include_directories(sk8rhi PUBLIC include)
target_compile_features(sk8rhi PUBLIC cxx_std_17)
set_target_properties(sk8rhi PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_definitions(sk8rhi PRIVATE
  SK8RHI_D3D12=$<BOOL:${SK8RHI_D3D12}>
  SK8RHI_VULKAN=$<BOOL:${SK8RHI_VULKAN}>
  _CRT_SECURE_NO_WARNINGS
)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(sk8rhi PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif()

if(SK8RHI_D3D12)
  target_link_libraries(sk8rhi PUBLIC d3d12 dxgi dxguid)
endif()
if(WIN32)
  target_link_libraries(sk8rhi PUBLIC user32)
endif()
if(SK8RHI_VULKAN)
  # SYSTEM: third-party headers are not ours to make warning-clean.
  target_include_directories(sk8rhi SYSTEM PRIVATE
    "${SK8RHI_VULKAN_DEPS_DIR}/vulkan-headers/include"
    "${SK8RHI_VULKAN_DEPS_DIR}/volk"
    "${SK8RHI_VULKAN_DEPS_DIR}/vulkan-memory-allocator/include"
  )
  target_compile_definitions(sk8rhi PRIVATE VK_NO_PROTOTYPES)
  set_source_files_properties("${SK8RHI_VULKAN_DEPS_DIR}/volk/volk.c" PROPERTIES COMPILE_OPTIONS "-w")
  if(WIN32)
    target_compile_definitions(sk8rhi PRIVATE VK_USE_PLATFORM_WIN32_KHR)
  endif()
  # Non-Windows: NativeWindow::Kind::kSdl3 windows get their surface from
  # SDL_Vulkan_CreateSurface when the build has an SDL3 target (checked at
  # generate time, so it may be added after this directory). Without one the
  # window owner passes NativeWindow::create_vk_surface.
  option(SK8RHI_WITH_SDL3 "Vulkan surfaces of SDL3 windows through SDL_Vulkan_CreateSurface (non-Windows)" ON)
  if(NOT WIN32 AND SK8RHI_WITH_SDL3)
    target_link_libraries(sk8rhi PRIVATE
      "$<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,$<TARGET_NAME_IF_EXISTS:SDL3::SDL3>>")
    target_compile_definitions(sk8rhi PRIVATE
      "SK8RHI_SDL3=$<OR:$<TARGET_EXISTS:SDL3::SDL3-static>,$<TARGET_EXISTS:SDL3::SDL3>>")
  endif()
endif()

if(SK8RHI_BUILD_TEST)
  add_subdirectory(../rhi_test "${CMAKE_CURRENT_BINARY_DIR}/rhi_test")
endif()
