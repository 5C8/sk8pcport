// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Bit utilities of the data tracking system.

#include "dataman/datatracking/util/datatracking_util.h"

namespace DataSystem {

// 0x8391FC60
int BitCount(unsigned int bits)
{
    // Each step clears the lowest set bit.
    int count = 0;
    while (bits != 0)
    {
        ++count;
        bits &= bits - 1;
    }
    return count;
}

} // namespace DataSystem
