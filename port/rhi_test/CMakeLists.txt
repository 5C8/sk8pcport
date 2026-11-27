# rhi_test: self-checking test of sk8rhi. Built from port/rhi (its
# CMakeLists adds this directory when SK8RHI_BUILD_TEST is on).
#
# Shaders are compiled at build time by dxc into DXIL (D3D12) and SPIR-V
# (Vulkan) and embedded; nothing compiles shaders at run time.

set(SK8RHI_DXC "" CACHE FILEPATH "dxc.exe with SPIR-V support (default: RE_PC_DXC, else dxc on the PATH)")
if(NOT SK8RHI_DXC)
  set(SK8RHI_DXC_FOUND "${RE_PC_DXC}")
  if(NOT SK8RHI_DXC_FOUND)
    find_program(SK8RHI_DXC_FOUND dxc)
  endif()
  set(SK8RHI_DXC_EXE "${SK8RHI_DXC_FOUND}")
else()
  set(SK8RHI_DXC_EXE "${SK8RHI_DXC}")
endif()
if(NOT SK8RHI_DXC_EXE)
  message(FATAL_ERROR "rhi_test: dxc not found; set SK8RHI_DXC")
endif()

set(_shader_src "${CMAKE_CURRENT_SOURCE_DIR}/shaders/test.hlsl")
set(_shader_out "${CMAKE_CURRENT_BINARY_DIR}/shaders")
set(_bin2h "${CMAKE_CURRENT_SOURCE_DIR}/../rhi/cmake/bin2h.cmake")
file(MAKE_DIRECTORY "${_shader_out}")

# Vulkan placement of the binding plan (see main.cpp MakeLayout):
#   set 0: binding 0 = vertex b0, binding 1 = pixel b0
#   set 1: bindings 0.. = t0.., bindings 32.. = s0..
set(_vk_vs -fvk-bind-register b0 0 0 0)
set(_vk_ps -fvk-bind-register b0 0 1 0
           -fvk-bind-register t0 0 0 1 -fvk-bind-register t1 0 1 1
           -fvk-bind-register s0 0 32 1 -fvk-bind-register s1 0 33 1)

set(_shader_headers)
function(rhi_test_shader name profile define)
  if(profile MATCHES "^vs")
    set(_vk ${_vk_vs})
  else()
    set(_vk ${_vk_ps})
  endif()
  set(_dxil "${_shader_out}/${name}.dxil")
  set(_spv "${_shader_out}/${name}.spv")
  set(_h "${_shader_out}/${name}.h")
  set(_spirv_cmds)
  if(SK8RHI_VULKAN)
    set(_spirv_cmds
      COMMAND "${SK8RHI_DXC_EXE}" -nologo -T ${profile} -E main -D ${define}=1 -O3
              -spirv -fspv-target-env=vulkan1.1 ${_vk} -Fo "${_spv}" "${_shader_src}")
  endif()
  add_custom_command(
    OUTPUT "${_h}"
    COMMAND "${SK8RHI_DXC_EXE}" -nologo -T ${profile} -E main -D ${define}=1 -O3
            -Fo "${_dxil}" "${_shader_src}"
    ${_spirv_cmds}
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${_dxil}" "-DOUTPUT=${_shader_out}/${name}_dxil.h"
            -DSYMBOL=${name}_dxil -P "${_bin2h}"
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${_spv}" "-DOUTPUT=${_shader_out}/${name}_spv.h"
            -DSYMBOL=${name}_spv -P "${_bin2h}"
    COMMAND ${CMAKE_COMMAND} -E touch "${_h}"
    DEPENDS "${_shader_src}" "${_bin2h}"
    COMMENT "dxc ${name}"
    VERBATIM)
  set(_shader_headers ${_shader_headers} "${_h}" PARENT_SCOPE)
endfunction()

rhi_test_shader(vs_main    vs_6_0 VS_MAIN)
rhi_test_shader(ps_color   ps_6_0 PS_COLOR)
rhi_test_shader(ps_tex2d   ps_6_0 PS_TEX2D)
rhi_test_shader(ps_cube    ps_6_0 PS_CUBE)
rhi_test_shader(ps_tex3d   ps_6_0 PS_TEX3D)
rhi_test_shader(ps_depth   ps_6_0 PS_DEPTH)
rhi_test_shader(ps_stencil ps_6_0 PS_STENCIL)

add_executable(rhi_test main.cpp ${_shader_headers})
target_include_directories(rhi_test PRIVATE "${_shader_out}")
target_link_libraries(rhi_test PRIVATE sk8rhi)
target_compile_definitions(rhi_test PRIVATE _CRT_SECURE_NO_WARNINGS)
set_target_properties(rhi_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
