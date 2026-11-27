// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The small block allocator setup of the game's xcore allocator: how many blocks each size bin of
/// the small block heap holds (included once, by scaffoldxallocator.cpp; xcore reads the table
/// through xcore::GetSmallBlockSetup).

#ifndef SCAFFOLD_CORE_MEMORY_MEMSMALLBLOCKSETUP_H
#define SCAFFOLD_CORE_MEMORY_MEMSMALLBLOCKSETUP_H

#if defined _MSC_VER
    #pragma once
#endif

/// The block count of each of the 128 small block size bins, smallest bin first.
static const int SmallBlockBinSizes[128] = {
    27948, 58716, 15356, 7910, 2370, 4542, 288, 5139, 800, 1001, 84, 892, 3091, 2024, 689, 191,
    682, 64, 952, 8409, 229, 1450, 33, 670, 68, 241, 7, 71, 3, 63, 29, 113,
    49, 16, 11, 14, 202, 4, 80, 8, 9, 12, 40, 13, 8, 3, 14, 12,
    5, 15, 0, 14, 9, 3, 11, 14, 1, 31, 1, 6, 4, 2, 7, 107,
    7, 2, 11, 11, 17, 5, 2, 10, 8, 3, 107, 8, 21, 12, 5, 26,
    0, 7, 11, 12, 5, 9, 5, 4, 14, 1, 9, 0, 4, 7, 0, 7,
    11, 5, 2, 9, 1, 7, 4, 4, 4, 0, 1, 11, 1, 0, 8, 5,
    7, 1, 0, 14, 2, 3, 6, 5, 0, 12, 6, 9, 0, 1, 2, 8
};

#endif // SCAFFOLD_CORE_MEMORY_MEMSMALLBLOCKSETUP_H
