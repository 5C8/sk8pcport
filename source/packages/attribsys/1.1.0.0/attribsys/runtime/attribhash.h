// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The attribute system's 64-bit hash (Bob Jenkins' lookup8), behind every attribute, class,
/// collection, type and asset key.
/// AttribSys.lib shipped without debug info: this header was rebuilt from the binary (the PDB file
/// lists name it; every module that includes attribsys.h lists it). What it declared beyond the
/// two StringHash64 overloads (attribhash64.cpp) is not known.

#ifndef ATTRIBSYS_RUNTIME_ATTRIBHASH_H
#define ATTRIBSYS_RUNTIME_ATTRIBHASH_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Attrib {

/// The hash of a string (without its terminator); 0 for NULL or an empty string.
unsigned __int64 StringHash64(const char *k);

/// The hash of bytes bytes of memory; 0 for NULL or no bytes.
unsigned __int64 StringHash64(const void *k, unsigned int bytes);

} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_ATTRIBHASH_H
