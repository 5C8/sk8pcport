# mods/highcam/mod.cmake - the High Cam mod (Skate 3's high camera option), included by mods/mods.cmake.
# Removal: mods/highcam/README.md.
option(SK8_MOD_HIGHCAM "High Cam mod (Skate 3's high camera; mods/highcam/README.md)" ON)
if(SK8_MOD_HIGHCAM)
  file(GLOB_RECURSE _hc_sources CONFIGURE_DEPENDS ${SK8_MOD_DIR}/src/*.cpp)
  add_library(sk8mod_highcam OBJECT ${_hc_sources})
  sk8_configure_target(sk8mod_highcam)
  target_include_directories(sk8mod_highcam PRIVATE ${SK8_MOD_DIR}/include ${SK8_MOD_DIR}/src ${SK8_MOD_DIR}/..)
  sk8_force_include(sk8mod_highcam ${SK8_SRC}/sk8/code/pch.h)
  sk8_force_include(sk8mod_highcam ${CMAKE_BINARY_DIR}/generated/sk8mods_config.h)
  foreach(lib IN LISTS SK8_LIBRARIES)   # the hook header, for the force-included sk8mods_config.h
    target_include_directories(${lib} PRIVATE ${SK8_MOD_DIR}/include)
  endforeach()
endif()
