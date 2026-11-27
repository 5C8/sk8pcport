# sk8audio_pc: the PC audio output behind rwaudiocore's Dac (include/sk8pc/audiosink.h): a pull-model sink with
# XAudio2 2.9 on Windows (system DLL, loaded at run time), null and WAV backends everywhere. SDL3 / PipeWire
# (Linux) and AAudio (Android) backends go here later behind the same interface.
add_library(sk8audio_pc STATIC audiosink.cpp)
if(WIN32)
  target_sources(sk8audio_pc PRIVATE audiosink_xaudio2.cpp)
  target_link_libraries(sk8audio_pc PUBLIC ole32)
else()
  # SDL3 audio (PipeWire / PulseAudio / ALSA) when the build has SDL3 (the game build adds it after this directory,
  # hence the generator expressions)
  target_sources(sk8audio_pc PRIVATE audiosink_sdl3.cpp)
  target_link_libraries(sk8audio_pc PUBLIC pthread
    "$<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,$<TARGET_NAME_IF_EXISTS:SDL3::SDL3>>")
  target_compile_definitions(sk8audio_pc PRIVATE
    "$<$<OR:$<TARGET_EXISTS:SDL3::SDL3-static>,$<TARGET_EXISTS:SDL3::SDL3>>:SK8AUDIO_HAVE_SDL3=1>")
endif()
target_include_directories(sk8audio_pc PUBLIC include)
set_target_properties(sk8audio_pc PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_definitions(sk8audio_pc PRIVATE _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0A00)

# Sink check (silent): out/build/<preset>/port/audio/pc/sk8audio_sink_test.exe [backend]
add_executable(sk8audio_sink_test EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/port/audio/test/audio_sink_test.cpp)
target_link_libraries(sk8audio_sink_test PRIVATE sk8audio_pc)
set_target_properties(sk8audio_sink_test PROPERTIES CXX_STANDARD 17)
