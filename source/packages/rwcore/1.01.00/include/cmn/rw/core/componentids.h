// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Component ids header of rwcore (1.01.00\include\cmn\rw\core): IDs for RW platform components. Mainly used
/// on object types for arenas.
///
/// Recreated (files1): the PDB names it in the file lists of 60 modules (AnimCommandSystem_lib.obj,
/// asset_lib.obj, ...), but no function or line record of the binary comes from it, so no code from it
/// survives. Its declarations and includes are unknown (the PDB keeps no type source lines). A newer version
/// is in the references: Extra AE
/// Stuff\Code\fifa\systems\extern\rwcore\1.04.02\include\cmn\rw\core\componentids.h.

#ifndef RWCORE_CORE_COMPONENTIDS_H
#define RWCORE_CORE_COMPONENTIDS_H

#if defined _MSC_VER
    #pragma once
#endif

/// PlasmaSDK types (PlasmaSDK.lib).
enum rwComponentID
{
    rwCOMPONENTID_NA = 0,
    rwCOMPONENTID_CORE = 1,
    rwCOMPONENTID_GRAPHICS = 2,
    rwCOMPONENTID_AUDIO = 3,
    rwCOMPONENTID_PHYSICS = 4,
    rwCOMPONENTID_NETWORK = 5,
    rwCOMPONENTID_AI = 6,
    rwCOMPONENTID_ANIMATION = 7,
    rwCOMPONENTID_COLLISION = 8,
    rwCOMPONENTID_PLATFORM = 9,
    rwCOMPONENTID_FORCEENUMSIZEINT = 2147483647,
};

#endif // RWCORE_CORE_COMPONENTIDS_H
