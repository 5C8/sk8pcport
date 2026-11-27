// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The frame header (DataSystem::FrameHeader): its bit-field size constants and the debug checks, which this build
/// compiles to nothing.

#include "dataman/datatracking/frameheader.h"

namespace DataSystem {

const unsigned int FrameHeader::kNumBitsInDBID;
const unsigned int FrameHeader::kNumBitsInPinSignature;
const unsigned int FrameHeader::kNumBitsInDataLocation;
const int FrameHeader::kSentinelSize;

/**
  \brief Checks the header's fields (empty in this build).
*/
// 0x8391FAD8
void FrameHeader::CheckIntegrity() const
{
}

/**
  \brief Writes the sentinel after the frame's data (empty in this build).
*/
// 0x8391FAE0
void FrameHeader::SetSentinel()
{
}

/**
  \brief Checks the sentinel after the frame's data (empty in this build).
*/
// 0x8391FAE8
void FrameHeader::CheckSentinel() const
{
}

} // namespace DataSystem
