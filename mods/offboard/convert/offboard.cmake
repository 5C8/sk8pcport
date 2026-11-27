# mods/offboard/convert/offboard.cmake - the OffBoard data step's frame (offboard_convert.h); every part has its own
# fragment (anim.cmake, vault.cmake, graph.cmake, audio.cmake) beside it, and pcfmt.cmake the PC conversion.
target_sources(sk8convert PRIVATE ${SK8MODS_FRAG_DIR}/offboard_step.cpp)
