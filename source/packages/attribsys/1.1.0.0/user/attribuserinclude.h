// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AttribSys user configuration header: what the game supplies to the attribute system, here its
/// allocator hooks (Attrib::Alloc/Attrib::Free forward to them).
///
/// Recreated: the Skate 1 PDB names it in the file lists of the units that include attribsys.h (Pch.obj,
/// codegen.obj, eventdefs.obj, messagedefs.obj, scaffold_lib.obj ...), and AttribSys 1.0.8.5's attribsys.h
/// includes it (Burnout Headers\SDKs\Packages\AttribSys). The declarations were in attribsys.h before;
/// the hooks are defined in sk8\code\main\skater_attribsys.cpp.

#ifndef ATTRIBSYS_USER_ATTRIBUSERINCLUDE_H
#define ATTRIBSYS_USER_ATTRIBUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

// The game's attribute system allocator (sk8\code\main\skater_attribsys.cpp).
void *UserAttribAlloc(unsigned int bytes, const char *name);
void UserAttribFree(void *ptr, unsigned int bytes, const char *name);

} // namespace Sk8

#endif // ATTRIBSYS_USER_ATTRIBUSERINCLUDE_H
