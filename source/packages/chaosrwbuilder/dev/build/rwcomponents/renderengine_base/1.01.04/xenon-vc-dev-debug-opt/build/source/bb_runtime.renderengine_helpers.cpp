// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The renderengine helpers' bulk-build unit (BB_runtime.renderengine_helpers.obj,
/// renderengine_helpers.lib): device, object type, mesh, state, vertex buffer, vertex program state
/// factory, texture and program buffer helpers compiled as one translation unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.renderengine_helpers.obj the sources below (DBI module source list). Order: the address of
// each member's first function in the module's line table (a bulk unit emits its members' code in
// include order). On the Xbox these sources were one translation unit: file statics are shared and the
// dynamic initializers run in this order. The two target sources have PC twins (helpers/target/pc),
// taken in the other branch.
#include "packages/renderengine_base/1.01.04/source/helpers/rwgdevicehelper.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/rwghelperobjecttypes.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/rwgmeshhelper.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/rwgstatehelper.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/rwgvertexbufferhelper.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/rwgvertexprogramstatefactory.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/helpers/target/xbox2/rwgtexturehelper.cpp"
#include "packages/renderengine_base/1.01.04/source/helpers/target/xbox2/native/rwgprogrambufferhelper.cpp"
#else
#include "packages/renderengine_base/1.01.04/source/helpers/target/pc/rwgtexturehelper.cpp"           // PC twin
#include "packages/renderengine_base/1.01.04/source/helpers/target/pc/native/rwgprogrambufferhelper.cpp" // PC twin
#endif
