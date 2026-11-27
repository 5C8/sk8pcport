// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shared null names for animation property and bone name fields (Util::FastString<30>).

#include "names.h"

// Names that stand for no name: nullStringName is the default of the name fields of the physics
// data, nullBoneName names no bone. Both are hashed from their strings by dynamic initializers
// (0x84128C20 and 0x841293C8, PDB lines 12 and 13, kept here).

const Util::FastString<30> nullStringName("nullString");
const Util::FastString<30> nullBoneName("nullBone");
