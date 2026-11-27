// (c) Electronic Arts. All Rights Reserved.

/// \file
/// anim_lib: the animation library (animatables, animation database, anim trees, the animation command
/// system's fetch and extract code, skater animation) compiled as one translation unit with the game's
/// precompiled header.

// The original is sk8\code\anim\anim_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/anim/Animatable.cpp"
#include "sk8/code/anim/DataBase.cpp"
#include "sk8/code/anim/DataBaseManager.cpp"
#include "sk8/code/anim/AnimCSManager.cpp"
#include "sk8/code/anim/playbackdata.cpp"
#include "sk8/code/anim/skateranim.cpp"
#include "sk8/code/anim/curve.cpp"
#include "sk8/code/anim/rawcurve.cpp"
#include "sk8/code/anim/animtree/phaseblend.cpp"
#include "sk8/code/anim/animtree/blendspace.cpp"
#include "sk8/code/anim/animtree/switchnode.cpp"
#include "sk8/code/anim/animtree/clip.cpp"
#include "sk8/code/anim/animtree/channelblend.cpp"
#include "sk8/code/anim/animtree/blendposebuffer.cpp"
#include "sk8/code/anim/animtree/settableatt.cpp"
#include "sk8/code/anim/animcmd/animsys.cpp"
#include "sk8/code/anim/shared/ls.cpp"
#include "sk8/code/anim/shared/names.cpp"
#include "sk8/code/anim/animcmd/extractpacked.cpp"
#include "sk8/code/anim/channelanimatable.cpp"
#include "sk8/code/anim/skateranimshared.cpp"
#include "sk8/code/anim/skaternames.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x8283D208: PoolStackElement::PoolStackElement (compiler-generated)
// 0x8283E160: AnimCmdSys::IJobScheduler::IJobScheduler (compiler-generated)
// 0x8283E330: Anim::ChannelAnimatable::Channel::~Channel (compiler-generated)
// 0x8283E5B0: Sk8::TableSyncToken::~TableSyncToken (compiler-generated)
// 0x8283E6D8: Sk8::ValueSyncToken<bool>::~ValueSyncToken (compiler-generated)
// 0x8283FA88: AnimCmdSys::IFetchFrame::IFetchFrame (compiler-generated)
// 0x82844530: Anim::SQTData::SQTData (compiler-generated)
// 0x82845520: Anim::AnimCmd::AnimJobScheduler::AnimJobScheduler (compiler-generated)
// 0x82845538: Anim::AnimCmd::AnimJobScheduler::~AnimJobScheduler (compiler-generated)
// 0x82847DA0: Anim::AnimCmd::ExtractType::ExtractType (compiler-generated)
// 0x828486B8: AnimCmdSys::SQTExt::SQTExt (compiler-generated)
// 0x82849BC0: eastl::fixed_vector_allocator<8,5,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<8,5,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x8284E260: eastl::fixed_vector<Anim::AnimTree::SettableAtt,30,0,xcore::eastl_allocator<2,1> >::~fixed_vector (compiler-generated)
// 0x8284E270: eastl::vector_map<Util::FastString<36>,Anim::DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,Anim::DataHeaderSt *>,eastl::allocator> >::~vector_map (compiler-generated)
// 0x8284E318: eastl::list<Anim::DataBase const *,eastl::allocator>::~list (compiler-generated)
// 0x8284F558: xcore::xfixed_vector<Anim::AnimTree::SettableAtt,30,2,1,0>::xfixed_vector (compiler-generated)
// 0x8284F5A8: eastl::map<Util::FastString<30>,Util::FastString<30>,eastl::less<Util::FastString<30> >,eastl::fixed_node_pool<56,6,4,0,0,xcore::eastl_allocator<2,0> > >::~map (compiler-generated)
// 0x8284F6F8: eastl::hash_map<Util::FastString<36>,Anim::ChannelAnimatable::Channel *,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82851190: Anim::ContactAttr::operator=(const Anim::ContactAttr &) (compiler-generated)
// 0x828511E8: eastl::fixed_list<PoolStack<Anim::AnimTree::Animation> *,4,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82851350: Anim::AnimTree::SettableAtts::SettableAtts (compiler-generated)
// 0x82851370: Anim::AnimTree::SettableAtts::~SettableAtts (compiler-generated)
// 0x82851378: Anim::AnimTree::Attributes::Attributes (compiler-generated)
// 0x82851398: Anim::AnimTree::Attributes::~Attributes (compiler-generated)
// 0x828513A0: Anim::TreeStore::~TreeStore (compiler-generated)
// 0x82851450: Anim::TransitionStore::~TransitionStore (compiler-generated)
// 0x828515D8: eastl::fixed_map<Util::FastString<30>,Util::FastString<30>,6,0,eastl::less<Util::FastString<30> >,xcore::eastl_allocator<2,0> >::~fixed_map (compiler-generated)
// 0x82857CC8: Sk8::Skater::SkaterAnimShared::WipeoutRecoverGraphPoint::WipeoutRecoverGraphPoint(const Sk8::Skater::SkaterAnimShared::WipeoutRecoverGraphPoint &) (compiler-generated)
// 0x82858320: eastl::pair<Util::FastString<36>,int>::pair(const eastl::pair<Util::FastString<36>,int> &) (compiler-generated)
// 0x828583E0: Sk8::Skater::SkaterAnimShared::WipeoutRecoverGraphPoint::operator=(const Sk8::Skater::SkaterAnimShared::WipeoutRecoverGraphPoint &) (compiler-generated)
// 0x82859C78: xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > >::xfixed_map (compiler-generated)
// 0x828630C0: Anim::AnimTree::SettableAtt::operator=(const Anim::AnimTree::SettableAtt &) (compiler-generated)
// 0x82866E50: Anim::AnimTree::SettableAtt::SettableAtt(const Anim::AnimTree::SettableAtt &) (compiler-generated)
