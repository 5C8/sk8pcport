// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The audio objects library's bulk-build unit (audioobjs_lib.obj): the globals the PDB gives no
/// source line, and the list of the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module audioobjs_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in audioobjs_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/audio/SFXCTL/sfxctl.cpp"
#include "sk8/code/audio/SFXCTL/SFXCTL_3DObjPos.cpp"
#include "sk8/code/audio/SFXCTL/SFXCTL_Physics.cpp"
#include "sk8/code/audio/SFXCTL/SFXCTL_TrafficCarPhysics.cpp"
#include "sk8/code/audio/SFXCTL/SFXCTL_PedestrianPhysics.cpp"
#include "sk8/code/audio/SFXCTL/sfxctl_3dtrafficcarpos.cpp"
#include "sk8/code/audio/SFXCTL/sfxctl_collision.cpp"
#include "sk8/code/audio/SFXCTL/sfxctl_musicpos.cpp"
#include "sk8/code/audio/SFXCTL/sfxctl_emitter.cpp"
#include "sk8/code/audio/SFXCTL/sfxctl_crowd.cpp"
#include "sk8/code/audio/SFXObj/sfxobjbase.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Contacts.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Cracks.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Rail.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_SkateBoard.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_tricks.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_wheels.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_plugintest.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_announcer.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_cameraman.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Music.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_collision.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Ambience.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_master.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_trafficengine.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_traffichorn.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_trafficskids.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_TrafficWoosh.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_PedestrianFootSteps.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_pedestrianspeech.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_playerspeech.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Clothing.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_emitter.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_enums.cpp"   // no code in the final build
#include "sk8/code/audio/SFXObj/sfxobj_treatments.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Reverb.cpp"
#include "sk8/code/audio/SFXObj/SFXObj_Crowd.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_nis.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_pause.cpp"
#include "sk8/code/audio/SFXObj/sfxobj_speech.cpp"

#include "audio/SFXCTL/sfxctl_pedestrianphysics.hpp"
#include "audio/SFXCTL/sfxctl_physics.hpp"

namespace Sk8 {
namespace Audio {

// SPEED_OF_SOUND and the type descriptors of the 3D position controllers are defined in
// SFXCTL_Physics.cpp and SFXCTL_PedestrianPhysics.cpp (their .data order follows the unit order).

} // namespace Audio
} // namespace Sk8

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x829056E8: Attrib::TAttrib<float>::~TAttrib (compiler-generated)
// 0x82909090: Attrib::TAttrib<Sk8::PointNegGraphData4>::~TAttrib (compiler-generated)
// 0x82909098: Attrib::TAttrib<Sk8::PointNegGraphData4>::operator=(const Attrib::TAttrib<Sk8::PointNegGraphData4> &) (compiler-generated)
// 0x829213D8: Sk8::Audio::SFXObj_Reverb::RvrbParms::RvrbParms (compiler-generated)
// 0x82921420: Sk8::Audio::SFXObj_Reverb::RvrbParms::~RvrbParms (compiler-generated)
// 0x82921C20: Sk8::Audio::EnvelopeInterpolator::~EnvelopeInterpolator (compiler-generated)
// 0x82922638: Sk8::Audio::SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2>::Ref3D(const Sk8::Audio::SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> &) (compiler-generated)
// 0x82922C78: Sk8::Audio::SFXCTL_3DPlayerPos::SFXCTL_3DPlayerPos (compiler-generated)
// 0x82922CC8: Sk8::Audio::SFXCTL_3DPlayerPos::~SFXCTL_3DPlayerPos (compiler-generated)
// 0x82922DC8: Sk8::Audio::SFXCTL_3DBoardPos::SFXCTL_3DBoardPos (compiler-generated)
// 0x82922E18: Sk8::Audio::SFXCTL_3DBoardPos::~SFXCTL_3DBoardPos (compiler-generated)
// 0x82922FF0: Sk8::AudioPresentation::SkaterData::SkaterData(const Sk8::AudioPresentation::SkaterData &) (compiler-generated)
// 0x82923FA8: Sk8::Audio::SFXCTL_3DPedestrianPos::SFXCTL_3DPedestrianPos (compiler-generated)
// 0x82923FF8: Sk8::Audio::SFXCTL_3DPedestrianPos::~SFXCTL_3DPedestrianPos (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes, the
// default constructor closures of Attrib::Gen::aud_skateboard and aud_flange, and the atexit
// destructors of the console variables its sources define.
