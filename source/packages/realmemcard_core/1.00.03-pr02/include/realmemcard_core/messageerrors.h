// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore result codes.
///
/// Recreated: the PDB module file lists name this header (the realmemcard_xenon units that use MessageQueue),
/// but the tree had no copy; enum _ErrorCode moved here from message.h.

#ifndef REALMEMCARD_CORE_MESSAGEERRORS_H
#define REALMEMCARD_CORE_MESSAGEERRORS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace RealmcCore {

/// Result codes of the memory-card library.
enum _ErrorCode
{
    ERR_SUCCESS = 0,
    ERR_FAILED = 1,
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGEERRORS_H
