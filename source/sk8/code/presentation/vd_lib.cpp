// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The visual director library's bulk-build unit (vd_lib.obj): the list of the compiler-generated
/// functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module vd_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in vd_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/presentation/visualdirector/visualdirector.cpp"
#include "sk8/code/presentation/visualdirector/vdpresentationstate.cpp"
#include "sk8/code/presentation/visualdirector/vdsimulationstate.cpp"
#include "sk8/code/presentation/visualdirector/vdwriter.cpp"
#include "sk8/code/presentation/visualdirector/vdreader.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82E84A10: Sk8::VisualDirector::VDReader_Transform::VDReader_Transform (compiler-generated)
// 0x82E84D80: Sk8::VisualDirector::VDWriter_TransformInfo::VDWriter_TransformInfo(const Sk8::VisualDirector::VDWriter_TransformInfo &) (compiler-generated)
// 0x82E84E28: Sk8::VisualDirector::VDWriter_TransformInfo::operator=(const Sk8::VisualDirector::VDWriter_TransformInfo &) (compiler-generated)
// 0x82E84E38: Sk8::VisualDirector::VD_BoxInfo::operator=(const Sk8::VisualDirector::VD_BoxInfo &) (compiler-generated)
// 0x82E85740: eastl::array<Sk8::VisualDirector::VD_PersonalBestInfo,11>::array (compiler-generated)
// 0x82E85D40: Sk8::VisualDirector::VD_RaceGatesInfo::VD_RaceGatesInfo (compiler-generated)
// 0x82E85D88: Sk8::VisualDirector::VD_SpotGatesInfo::VD_SpotGatesInfo (compiler-generated)
// 0x82E86118: Sk8::VisualDirector::VDReader_Signup::VDReader_Signup (compiler-generated)
// 0x82E86160: Sk8::VisualDirector::VDWriter_Signup::VDWriter_Signup(const Sk8::VisualDirector::VDWriter_Signup &) (compiler-generated)
// 0x82E86238: Sk8::VisualDirector::VDWriter_Signup::operator=(const Sk8::VisualDirector::VDWriter_Signup &) (compiler-generated)
// 0x82E894C8: eastl::fixed_vector<Sk8::VisualDirector::VD_BoxInfo,16,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E8AC50: Sk8::VisualDirector::VDSimulationState::Implementation::Implementation (compiler-generated)
