# mods/sk8mods/convert/convert.cmake - the mods' optional data steps in sk8convert (mod_data.h).
# Included by port/converter/CMakeLists.txt (its one mods hook) after the sk8conv library and the sk8convert
# executable exist. Every mods/<mod>/convert/*.cmake is a fragment of that mod: it adds its sources to sk8convert
# (static SK8MODS_DATA_STEP registrations, so they go into the executable, not the library) and may add its own
# test tools. Deleting a mod folder deletes its fragments.
get_filename_component(SK8MODS_ROOT ${CMAKE_CURRENT_LIST_DIR}/../.. ABSOLUTE)
set(SK8MODS_CONVERT_DIR ${CMAKE_CURRENT_LIST_DIR})
target_sources(sk8convert PRIVATE ${CMAKE_CURRENT_LIST_DIR}/mod_data.cpp)
target_sources(sk8convert PRIVATE ${CMAKE_CURRENT_LIST_DIR}/s3vault.cpp)
target_sources(sk8convert PRIVATE ${CMAKE_CURRENT_LIST_DIR}/s3camera_shots.cpp)
target_include_directories(sk8convert PRIVATE ${SK8MODS_ROOT})
target_compile_definitions(sk8convert PRIVATE SK8CONV_MOD_DATA=1)

# Data steps compute floating point results that must match the reference tools bit for bit: no contraction.
function(sk8mods_convert_flags target)
  target_include_directories(${target} PRIVATE ${SK8MODS_ROOT})
  if(NOT MSVC OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    target_compile_options(${target} PRIVATE -ffp-contract=off)
  else()
    target_compile_options(${target} PRIVATE /fp:precise)
  endif()
endfunction()
sk8mods_convert_flags(sk8convert)

# Dev builds: SK8MODS_CONVERT_ONLY = a regex; only fragments whose path matches are included.
set(SK8MODS_CONVERT_ONLY "" CACHE STRING "mods data steps: include only the fragments whose path matches this regex")
file(GLOB _sk8mods_frags LIST_DIRECTORIES false ${SK8MODS_ROOT}/*/convert/*.cmake)
list(SORT _sk8mods_frags)
foreach(_f IN LISTS _sk8mods_frags)
  if(_f MATCHES "/sk8mods/convert/")
    continue()
  endif()
  if(SK8MODS_CONVERT_ONLY AND NOT _f MATCHES "${SK8MODS_CONVERT_ONLY}")
    continue()
  endif()
  get_filename_component(SK8MODS_FRAG_DIR ${_f} DIRECTORY)
  include(${_f})
endforeach()
