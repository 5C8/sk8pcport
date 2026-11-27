// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ICE (in-game cinematic engine) library's bulk-build unit (ice_lib.obj): the list of the
/// compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module ice_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in ice_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/ice/sk8/iceuserrender.cpp"
#include "sk8/code/ice/sk8/ICEUserFile.cpp"
#include "sk8/code/ice/sk8/iceuserinput.cpp"
#include "sk8/code/ice/sk8/iceuserscene.cpp"
#include "sk8/code/ice/sk8/iceusergeneric.cpp"
#include "sk8/code/ice/sk8/iceusercamera.cpp"
#include "sk8/code/ice/sk8/iceusertimer.cpp"
#include "sk8/code/ice/sk8/iceuseranchor.cpp"
#include "sk8/code/ice/sk8/iceuserworldmanager.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelevents.cpp"
#include "sk8/code/ice/sk8/channels/ICEUserChannelOverlays.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelfocus.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelrawfocus.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannellens.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelfade.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannellightrig.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelletterbox.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchanneltonemap.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelmotionblur.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelbloom.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelnoise.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelbrightness.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelfisheye.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelfog.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelnearfar.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelcontrast.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelgreyscale.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelsaturate.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchanneltint.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelpostmodulate.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelpostquantise.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelpostbrightness.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelcharactereffectmask.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelaudioeffect.cpp"
#include "sk8/code/ice/sk8/channels/iceuserchannelaudiomusic.cpp"
#include "sk8/code/ice/sk8/channels/ICEUserChannelAudioSpeech.cpp"
#include "sk8/code/ice/sk8/channels/ICEUserChannelAudioPost.cpp"
#include "sk8/code/ice/sk8/channels/ICEUserChannelFreeze.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// Poly's default constructor is the inlined Vector3() of its four vertices (16 zero stores).
// 0x82A68D20: Sk8::Render::SimpleDraw::QuadListColoured::~QuadListColoured (compiler-generated)
// 0x82A68DB0: Sk8::Render::SimpleDraw::Draw_QuadListColoured::~Draw_QuadListColoured (compiler-generated)
// 0x82A712F8: ICE::Poly::Poly (compiler-generated)
// 0x82A7A5F8: eastl::queue<ICEAction,eastl::deque<ICEAction,eastl::allocator,32> >::~queue (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of the ICE classes and
// the atexit destructors of the console variables its sources define.
