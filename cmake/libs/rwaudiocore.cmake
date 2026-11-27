# The rwaudiocore library build defined RWAUDIOCORE_LIBRARY and XMDEBUG (vcproj/BB_runtime.rwaudiocore.cpp,
# pkgflags.json): the library's own view of Hilbert (::MyIir2), PacketPlayer and SndPlayer1, and the XMAssert
# calls of the time-stretch plug-in.
target_compile_definitions(${lib} PRIVATE RWAUDIOCORE_LIBRARY XMDEBUG)
# PC twins (plugins/pc/dac_pc.cpp, decoders/pc/deceaxma_pc.cpp): the audio sink and the XMA decoder loader.
target_link_libraries(${lib} PUBLIC sk8audio_pc sk8xma_loader)
