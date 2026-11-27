// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwpcore (rigid bodies and the solver) bulk-build unit (BB_runtime.rwpcore.obj): its sources compiled
/// as one translation unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.rwpcore.obj (rwpcore.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/rwphysics_base/5.01.00/source/physics/core/rigidbody/host/xbox2/rwprigidbody.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/rwpsimulationworkspace.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpanubis.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpbatchdynamicupdate.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpcontactbatchcompiler.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpcontactbatchspy.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpcontactjacobian.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpdrivebatchcompiler.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpdrivebatchspy.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpdrivejacobian.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwphorus.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpisis.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpjointbatchcompiler.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpjointbatchspy.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpjointjacobian.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwposiris.cpp"
#include "packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpsimulation.cpp"
