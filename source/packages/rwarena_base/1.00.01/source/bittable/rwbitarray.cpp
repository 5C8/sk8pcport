// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::BitArray source of the BB_runtime.rwbittable bulk-build unit. The PDB names this file in that unit's
/// file list, but no function, data or initializer of the binary comes from it: rw::BitArray is inline
/// in bitarray.h (the out-of-line copies the binary has are COMDATs of other units). Contents otherwise
/// unknown. It includes bittable.h as well: the unit's .rdata has the base resource type names before
/// rwbittable.cpp's <new> data (bad allocation), so a file included before rwbittable.cpp brought
/// baseresource.h in (the unity test is 7/7 with this include, the .rdata identical).

#include "rw/core/bittable/bitarray.h"
#include "rw/core/bittable/bittable.h"
