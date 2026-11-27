// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The subframe header (DataSystem::Subframe): its sentinel size and the debug checks, which this build compiles
/// to nothing.

#include "dataman/datatracking/subframe.h"

namespace DataSystem {

const unsigned int Subframe::kSentinelSize = 8;

/**
  \brief Checks the sentinels of a frame's subframes (empty in this build).
  \param framedata     The frame's data.
  \param numsubframes  The number of subframes in it.
*/
// 0x8391FAF0
void Subframe::CheckSentinel(const char *framedata, int numsubframes)
{
}

/**
  \brief Writes the sentinel after the subframe's data (empty in this build).
*/
// 0x8391FAF8
void Subframe::SetSentinel()
{
}

/**
  \brief Checks the sentinel after the subframe's data (empty in this build).
*/
// 0x8391FB00
void Subframe::CheckSentinel() const
{
}

} // namespace DataSystem
