// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world RAIN (road network) library's bulk-build unit (livingworldrain_lib.obj): the list of the compiler-generated
/// functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module livingworldrain_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in livingworldrain_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/livingworld/rain/pin.cpp"
#include "sk8/code/livingworld/rain/curve.cpp"
#include "sk8/code/livingworld/rain/dyncurve.cpp"
#include "sk8/code/livingworld/rain/segment.cpp"
#include "sk8/code/livingworld/rain/sidewalk.cpp"
#include "sk8/code/livingworld/rain/road.cpp"
#include "sk8/code/livingworld/rain/superroad.cpp"
#include "sk8/code/livingworld/rain/passage.cpp"
#include "sk8/code/livingworld/rain/dynpassage.cpp"
#include "sk8/code/livingworld/rain/intersection.cpp"
#include "sk8/code/livingworld/rain/trafficlight.cpp"
#include "sk8/code/livingworld/rain/RAINPedNavIterator.cpp"
#include "sk8/code/livingworld/rain/pedrainnode.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82B5AEB8: Sk8::LivingWorld::RAIN::IRAINItem::IRAINItem (compiler-generated)
// 0x82B5B5F0: Sk8::LivingWorld::RAIN::Pin::Pin(const Sk8::LivingWorld::RAIN::Pin &) (compiler-generated)
// 0x82B5B618: Sk8::LivingWorld::RAIN::Curve::Curve(const Sk8::LivingWorld::RAIN::Curve &) (compiler-generated)
// 0x82B5BB80: Sk8::LivingWorld::RAIN::Pin::operator=(const Sk8::LivingWorld::RAIN::Pin &) (compiler-generated)
// 0x82B5BBA0: Sk8::LivingWorld::RAIN::Curve::operator=(const Sk8::LivingWorld::RAIN::Curve &) (compiler-generated)
// 0x82B5DFC8: Sk8::LivingWorld::RAIN::Segment::Segment(const Sk8::LivingWorld::RAIN::Segment &) (compiler-generated)
// 0x82B5E398: Sk8::LivingWorld::RAIN::Segment::operator=(const Sk8::LivingWorld::RAIN::Segment &) (compiler-generated)
// 0x82B5F630: eastl::list<unsigned int,eastl::allocator>::~list (compiler-generated)
// 0x82B60358: eastl::list<rw::math::vpu::VecFloat,eastl::allocator>::~list (compiler-generated)
// 0x82B69208: eastl::fixed_vector<unsigned int,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B694D0: eastl::fixed_vector<Sk8::Vehicle *,128,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B694D8: eastl::list<unsigned int,eastl::fixed_node_pool<12,16,4,0,0,eastl::allocator> >::~list (compiler-generated)
// 0x82B697E0: eastl::fixed_vector<Sk8::LivingWorld::RAIN::Pin,4,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B697F0: eastl::fixed_vector<Sk8::LivingWorld::RAIN::TrafficLight::tLightState,8,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82B6B528: eastl::fixed_list<unsigned int,16,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82B71E80: Sk8::LivingWorld::RAIN::Passage::operator=(const Sk8::LivingWorld::RAIN::Passage &) (compiler-generated)
// 0x82B724F0: Sk8::LivingWorld::RAIN::Passage::Passage(const Sk8::LivingWorld::RAIN::Passage &) (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
