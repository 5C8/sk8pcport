// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMaterialKey's static member: the null key (all words zero) that IsNULL compares against.

#include "materialman/materialkey.h"

// Statically initialized (the vftable and two zero words); the dynamic initializer only registers its
// atexit destructor.
cMaterialKey cMaterialKey::mNullKey;
