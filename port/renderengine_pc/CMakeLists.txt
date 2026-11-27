# sk8_renderengine_pc: the renderengine PC device core (docs/design_render_pc.md 6.1).
#
# C++17 (rhi.h needs it); the renderengine_base classes (C++14, game build flags) call into it through
# include/re_pc_core.h, which names only the RW4w32 structs of rw4w32_abi.h.

add_library(sk8_renderengine_pc STATIC
  src/re_pc_core.cpp
  src/re_pc_profile.cpp
  src/re_pc_memlog.cpp
  src/re_pc_perf.cpp
)
target_include_directories(sk8_renderengine_pc PUBLIC include)
target_include_directories(sk8_renderengine_pc PRIVATE ${CMAKE_SOURCE_DIR}/port/platform/include)
set_target_properties(sk8_renderengine_pc PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_definitions(sk8_renderengine_pc PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(sk8_renderengine_pc PRIVATE -Wall -Wno-unused-parameter -Wno-missing-field-initializers
                         -Wno-unused-function -ferror-limit=${SK8_ERROR_LIMIT})
endif()
target_link_libraries(sk8_renderengine_pc PUBLIC sk8rhi)

# The core's own shaders (final pass), compiled by dxc to DXIL and SPIR-V and embedded.
# RE_PC_DXC: cmake/sk8_deps.cmake (a pinned DirectXShaderCompiler release unless set), else dxc on the PATH.
if(NOT RE_PC_DXC)
  find_program(RE_PC_DXC dxc)
endif()
if(NOT RE_PC_DXC)
  message(FATAL_ERROR "sk8_renderengine_pc: dxc not found; set RE_PC_DXC")
endif()
set(_re_shader_src "${CMAKE_CURRENT_SOURCE_DIR}/shaders/final_pass.hlsl")
set(_re_shader_out "${CMAKE_CURRENT_BINARY_DIR}/shaders")
set(_re_bin2h "${CMAKE_SOURCE_DIR}/port/rhi/cmake/bin2h.cmake")
file(MAKE_DIRECTORY "${_re_shader_out}")
set(_re_vk -fvk-bind-register b0 0 0 0 -fvk-bind-register t0 0 0 1 -fvk-bind-register t1 0 1 1
           -fvk-bind-register s0 0 32 1)
set(_re_shader_headers)
foreach(_pair "final_vs;vs_6_0;VS_MAIN" "final_ps;ps_6_0;PS_MAIN" "depthbytes_ps;ps_6_0;DEPTHBYTES_PS" "depthbytes_ms_ps;ps_6_0;DEPTHBYTES_MS_PS")
  list(GET _pair 0 _name)
  list(GET _pair 1 _profile)
  list(GET _pair 2 _define)
  set(_h "${_re_shader_out}/${_name}.h")
  add_custom_command(
    OUTPUT "${_h}"
    COMMAND "${RE_PC_DXC}" -nologo -T ${_profile} -E main -D ${_define}=1 -O3 -Fo "${_re_shader_out}/${_name}.dxil" "${_re_shader_src}"
    COMMAND "${RE_PC_DXC}" -nologo -T ${_profile} -E main -D ${_define}=1 -O3 -spirv -fspv-target-env=vulkan1.1 ${_re_vk}
            -Fo "${_re_shader_out}/${_name}.spv" "${_re_shader_src}"
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${_re_shader_out}/${_name}.dxil" "-DOUTPUT=${_re_shader_out}/${_name}_dxil.h"
            -DSYMBOL=${_name}_dxil -P "${_re_bin2h}"
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${_re_shader_out}/${_name}.spv" "-DOUTPUT=${_re_shader_out}/${_name}_spv.h"
            -DSYMBOL=${_name}_spv -P "${_re_bin2h}"
    COMMAND ${CMAKE_COMMAND} -E touch "${_h}"
    DEPENDS "${_re_shader_src}" "${_re_bin2h}"
    COMMENT "dxc ${_name}"
    VERBATIM)
  list(APPEND _re_shader_headers "${_h}")
endforeach()
target_sources(sk8_renderengine_pc PRIVATE ${_re_shader_headers})
target_include_directories(sk8_renderengine_pc PRIVATE "${_re_shader_out}")

# Stage-1 smoke test of the core (own window: clear, present, read back). Not part of the game.
add_executable(re_core_smoke test/re_core_smoke.cpp)
set_target_properties(re_core_smoke PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON EXCLUDE_FROM_ALL ON)
target_link_libraries(re_core_smoke PRIVATE sk8_renderengine_pc)

# Post-FX program check on the GPU (port/shaders/tools/postfx_verify.py --gpu). Not part of the game.
add_executable(re_postfx_verify test/re_postfx_verify.cpp)
set_target_properties(re_postfx_verify PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON EXCLUDE_FROM_ALL ON)
target_link_libraries(re_postfx_verify PRIVATE sk8_renderengine_pc)

# re_arena_viewer: converted RW4w32 arenas drawn with the renderengine PC target and the game's own
# libraries (arena fixups, pegasus types, RWSH shaders from render.big). Not part of the game.
set(SK8CONV_DIR ${CMAKE_SOURCE_DIR}/port/converter)
add_library(re_viewer_data STATIC
  tools/re_viewer_data.cpp
  ${SK8CONV_DIR}/src/io.cpp
  ${SK8CONV_DIR}/src/job.cpp
  ${SK8CONV_DIR}/src/refpack.cpp
  ${SK8CONV_DIR}/src/big.cpp
  ${SK8CONV_DIR}/src/stream.cpp
)
set_target_properties(re_viewer_data PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON EXCLUDE_FROM_ALL ON)
target_include_directories(re_viewer_data PUBLIC tools PRIVATE ${SK8CONV_DIR}/include)
target_compile_definitions(re_viewer_data PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)

add_executable(re_arena_viewer tools/re_arena_viewer.cpp)
set_target_properties(re_arena_viewer PROPERTIES EXCLUDE_FROM_ALL ON)
sk8_configure_target(re_arena_viewer)
target_include_directories(re_arena_viewer PRIVATE tools)
target_link_libraries(re_arena_viewer PRIVATE
  renderengine_base pegasus rwarena_base rwphysics_base rwcore rwmath rwstdc ppmalloc xcore eathread eaassert
  EASTL rwfilesystem rwbigfile rwcodec xceedzip job_manager sk8_platform re_viewer_data sk8_renderengine_pc)
