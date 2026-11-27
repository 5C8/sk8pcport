# mods/offboard/convert/audio.cmake - OffBoard part "audio" (data/audio/offboard.big; audio_offboard.cpp,
# README_audio.md), a fragment of mods/sk8mods/convert/convert.cmake. The code-derived tables the part reads
# (tables/attrib_names_used.txt, tables/audio_accessor_keys.tsv: names and key hashes, no game values) are embedded at
# configure time as raw string literals; the checked-in remap table mods/offboard/src/audio/sk83_offboard_splices.h is
# compiled in to check the built table against it.
set(_ob_audio_gen ${CMAKE_CURRENT_BINARY_DIR}/offboard_audio_gen)
foreach(_pair "attrib_names_used.txt=offboard_audio_attrib_names.inc" "audio_accessor_keys.tsv=offboard_audio_accessor_keys.inc")
  string(REPLACE "=" ";" _pair "${_pair}")
  list(GET _pair 0 _src)
  list(GET _pair 1 _dst)
  set(_src ${SK8MODS_FRAG_DIR}/../tools/data/tables/${_src})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_src})
  file(READ ${_src} _txt)
  string(LENGTH "${_txt}" _len)
  set(_out "")
  set(_pos 0)
  while(_pos LESS _len)
    string(SUBSTRING "${_txt}" ${_pos} 8192 _piece)
    string(APPEND _out "R\"sk8tbl(${_piece})sk8tbl\"\n")
    math(EXPR _pos "${_pos} + 8192")
  endwhile()
  if(_out STREQUAL "")
    set(_out "\"\"\n")
  endif()
  file(WRITE ${_ob_audio_gen}/${_dst}.tmp "${_out}")
  configure_file(${_ob_audio_gen}/${_dst}.tmp ${_ob_audio_gen}/${_dst} COPYONLY)
endforeach()
target_sources(sk8convert PRIVATE ${SK8MODS_FRAG_DIR}/audio_offboard.cpp)
set_source_files_properties(${SK8MODS_FRAG_DIR}/audio_offboard.cpp PROPERTIES INCLUDE_DIRECTORIES ${_ob_audio_gen})
