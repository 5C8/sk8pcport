// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game UI bulk-build unit (ui_lib.obj, sk8/code/ui: PartyPlayUI, PlayerUI, SessionMarker,
/// SpectatorUI): the list of the compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module ui_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in ui_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/ui/PlayerUI.cpp"
#include "sk8/code/ui/SpectatorUI.cpp"
#include "sk8/code/ui/PartyPlayUI.cpp"
#include "sk8/code/ui/SessionMarker.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x830985D0: Sk8::IGameUI::IGameUI (compiler-generated)
// 0x83098A50: Sk8::ISessionMarker::ISessionMarker (compiler-generated)
// 0x830991D8: Sk8::PlayerUI::~PlayerUI (compiler-generated)
// 0x8309C820: Sk8::SessionMarker::~SessionMarker (compiler-generated)
// 0x8309DE80: Sk8::PartyPlayUI::~PartyPlayUI (compiler-generated)
// The implicit destructors above destroy the classes' Hermes::SmartHandle members (each one
// destroys its message handler when it holds one), ~PartyPlayUI then its PlayerUI base. The
// unit's other compiler output: the scalar deleting destructors of IGameUI, ISessionMarker,
// PlayerUI, SpectatorUI, SessionMarker and PartyPlayUI, and the atexit destructors
// (0x84332358..0x84332678) of the 26 console variables that the unit's sources and the headers
// they include define as statics (PlayerUI.cpp, audiosystem.h, lightrigpresentation.h,
// renderman.h, be_cac_defines.h, cacmanager.h, ROPAManager.h, be_unlockables.h).
