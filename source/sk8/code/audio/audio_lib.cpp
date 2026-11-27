// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The audio library's bulk-build unit (audio_lib.obj): data definitions the PDB gives no source
/// line (music section tables), and the list of the compiler-generated functions it attributes to
/// the unit. The Csis interface ids are in their projects' generated .cpp files.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module audio_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in audio_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/audio/aems_traffic.cpp"   // no code in the final build
#include "sk8/code/audio/audiocore.cpp"
#include "sk8/code/audio/audiosystem.cpp"
#include "sk8/code/audio/microphone.cpp"
#include "sk8/code/audio/registration.cpp"
#include "sk8/code/audio/sk8_aems_crowds.cpp"   // no code in the final build
#include "sk8/code/audio/sk8_aems_fe.cpp"   // no code in the final build
#include "sk8/code/audio/sk8_aems_foley.cpp"   // no code in the final build
#include "sk8/code/audio/sk8_aems_rolling.cpp"   // no code in the final build
#include "sk8/code/audio/sk8_aems_skateboard.cpp"   // no code in the final build
#include "sk8/code/audio/sk8_emitters_project.cpp"   // no code in the final build
#include "sk8/code/audio/sndbase.cpp"
#include "sk8/code/audio/SndUtils.cpp"
#include "sk8/code/audio/audioassetmanager.cpp"
#include "sk8/code/audio/splicer/splicemanager.cpp"
#include "sk8/code/audio/splicer/spliceobjects.cpp"
#include "sk8/code/audio/music/musicsystem.cpp"
#include "sk8/code/audio/music/musictasks.cpp"
#include "sk8/code/audio/music/musicdspvoice.cpp"
#include "sk8/code/audio/music/musicsidekick.cpp"
#include "sk8/code/audio/music/musicworld.cpp"
#include "sk8/code/audio/music/musicchase.cpp"
#include "sk8/code/audio/music/musicchallenge.cpp"
#include "sk8/code/audio/emittersystem.cpp"
#include "sk8/code/audio/sk8sampleplayerfactory.cpp"
#include "sk8/code/audio/pedestrianaudio.cpp"
#include "sk8/code/audio/speechsystem.cpp"
#include "sk8/code/audio/sk8speechsystem.cpp"
#include "sk8/code/audio/bufferutil.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// cNISWithMusicNonInstruct to sk8/code/audio/sk8speechsystem.cpp; sSectionNames_game, sSectionIDs_game and
// g_FXBusChannel to sk8/code/audio/music/musicsystem.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x828B7488: EA::Allocator::ICoreAllocator::ICoreAllocator (compiler-generated)
// 0x828B74A0: rw::audio::core::ITask::ITask (compiler-generated)
// 0x828BCEC0: Sk8::Audio::cAudioEventBroadcaster::~cAudioEventBroadcaster (compiler-generated)
// 0x828C0770: Sk8::Audio::tCollisionInfo::tCollisionInfo (compiler-generated)
// 0x828C0838: Sk8::Audio::tMaterialInfo::~tMaterialInfo (compiler-generated)
// 0x828C0940: Sk8::Audio::CrowdPodInfo::operator=(const Sk8::Audio::CrowdPodInfo &) (compiler-generated)
// 0x828C1380: Sk8::Audio::MicrophoneMan::Microphone::Microphone (compiler-generated)
// 0x828C5980: Sk8::Audio::MusicSystem::SoundSource::SoundSource(const Sk8::Audio::MusicSystem::SoundSource &) (compiler-generated)
// 0x828C5B30: Sk8::Audio::tMusicVolumeInfo::operator=(const Sk8::Audio::tMusicVolumeInfo &) (compiler-generated)
// 0x828C6298: Sk8::ITask::ITask (compiler-generated)
// 0x828C7350: Sk8::Audio::tEmitterInfo::tEmitterInfo (compiler-generated)
// 0x828C73D8: Sk8::Render::Debug::WireEllipsoid::~WireEllipsoid (compiler-generated)
// 0x828C7438: Sk8::Audio::SkateSamplePlayerFactory::SkateSamplePlayerFactory (compiler-generated)
// 0x828C7450: Sk8::Audio::SkateSamplePlayerFactory::~SkateSamplePlayerFactory (compiler-generated)
// 0x828C7590: Sk8::Audio::SkateSamplePlayer::~SkateSamplePlayer (compiler-generated)
// 0x828CA3E0: eastl::fixed_vector_allocator<4,512,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,512,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x828CB1D8: Sk8::Audio::RWAudioLFOTask::~RWAudioLFOTask (compiler-generated)
// 0x828D9800: eastl::list<Sk8::Audio::tAsyncInfo *,eastl::allocator>::~list (compiler-generated)
// 0x828DD190: Sk8::Audio::MusicSyncLoadTask::~MusicSyncLoadTask (compiler-generated)
// 0x828DD388: Sk8::Audio::MusicAsyncLoadTask::~MusicAsyncLoadTask (compiler-generated)
// 0x828DD570: Sk8::Audio::MusicCreateStreamTask::~MusicCreateStreamTask (compiler-generated)
// 0x828DD638: Sk8::Audio::MusicAcquireStreamTask::~MusicAcquireStreamTask (compiler-generated)
// 0x828DD710: Sk8::Audio::MusicCacheStreamDataTask::~MusicCacheStreamDataTask (compiler-generated)
// 0x828DD830: Sk8::Audio::MusicWaitTask::~MusicWaitTask (compiler-generated)
// 0x828DD900: Sk8::Audio::MusicEventTask::~MusicEventTask (compiler-generated)
// 0x828DD9B8: Sk8::Audio::MusicFadeTask::~MusicFadeTask (compiler-generated)
// 0x828E8B78: Util::PooledString::~PooledString (compiler-generated)
// 0x828F0DB0: eastl::fixed_vector<Sk8::Audio::tEmitterVolume *,512,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x828F6B30: Sk8::cManagedOctTree<Sk8::Audio::tEmitterVolume *,512>::tManagedOctTreeCollisionInfo::tManagedOctTreeCollisionInfo (compiler-generated)
